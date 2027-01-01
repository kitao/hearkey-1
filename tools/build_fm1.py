"""Build the USB installer with PI32V2 LLVM, PowerShell, Node.js and the Web toolchain."""

import base64
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import zlib

from installer import installer_page
from build_web import VERSION, SOURCE_URL, assemble_page, compile_firmware, replace_once

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build/fm1"
BIN = Path(os.environ.get("PI32_BIN", ".")).resolve()
PRODUCT = "FM-1_8960001"
VM_START = 471040
LTO = ["-O2", "--lto-newpm-passes=lto<O1>,iroutliner", "--mllvm=-pi32v2-large-program"]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def check_sources():
    manifest = Path("sdk/manifest.json").read_bytes()
    for name, expected in json.loads(manifest)["files"].items():
        if digest(Path(name).read_bytes()) != expected:
            raise ValueError(f"SDK file changed: {name}")
    app = sorted(p for p in Path("app").rglob("*") if p.is_file())
    files = [f"{p.as_posix()}:{digest(p.read_bytes())}" for p in app]
    identity = digest("\n".join(["dx7", digest(manifest), *files]).encode())
    values = ",".join(map(str, bytes.fromhex(identity)))
    (OUT / "build_identity.c").write_text(
        '#include "version.h"\n#include "layout.h"\n'
        f"const unsigned char fm1_build_id[32]={{{values}}};\n"
        "const struct fm1_firmware_layout fm1_layout={536576U,7U};\n"
        "const unsigned char fm1_update_identity[27]=FM1_UPDATE_PRODUCT;\n"
    )
    return identity, [p for p in app if p.suffix.lower() in (".c", ".s") and "synth" not in p.parts]


def prepare_tables():
    # Share one startup image between the 128 factory voices and the lesson data.
    # Both the instrument and the screen can be first to need the tables.
    bank = subprocess.check_output(
        [
            "node",
            "-e",
            """
        require('./sdk/WebUpdate.js');
        const stock = require('node:fs').readFileSync('sdk/firmware/FM-1_015.fwsc');
        process.stdout.write(FM1Web.inspectPackage(new Uint8Array(stock), true).factory);
    """,
        ]
    )
    if (
        len(bank) != 128 * 128
        or "VMEM SHA-256: " + digest(bank) not in Path("app/fm_factory.inc").read_text()
    ):
        raise ValueError("Unexpected factory bank")
    factory = Path("app/fm_factory.c").read_text()
    api = factory[factory.index("FM1_DSP_CODE const uint8_t *groove_fm_factory_raw") :]
    declaration = "extern void unpack_panel_labels(void);\n"
    (OUT / "fm_factory.c").write_text(
        factory[: factory.index('#include "fm_factory.inc"')]
        + 'static const uint8_t factory_raw[] __attribute__((section(".ear_tables")))={'
        + ",".join(map(str, bank))
        + "};\n"
        + declaration
        + replace_once(api, "factory_init();", "unpack_panel_labels();")
    )
    start = "void groove_screen_init(void)\n{"
    (OUT / "screen.c").write_text(
        replace_once(
            Path("app/screen.c").read_text(), start, declaration + start + "\n    unpack_panel_labels();"
        )
    )


def linker_script():
    ld = Path("sdk/config/linker.ld.in").read_text()
    heap = "    _HEAP_BEGIN = ALIGN(., 32);"
    end = "        . = ALIGN(32);\n        text_rodata_end = .;"
    for before, after in [
        ("@SBC_DECODER@", "sbc_decoder\n"),
        ("@ACL_TX_EXTRA@", "+ 1024"),
        ("@ACL_RX_EXTRA@", "+ 4096"),
        (".ram0_bss ALIGN(4)", ".ram0_bss ALIGN(32)"),
        ("    .text ALIGN(4):", "    /DISCARD/ : { *(.eh_frame .eh_frame.*) }\n    .text ALIGN(4):"),
        (end, "        KEEP(*(.ear_image))\n" + end),
        (
            heap,
            "    .ear_tables ALIGN(4) : { ear_table_start = .; *(.ear_tables) *(.ear_data.*) } > ram0\n"
            + heap,
        ),
    ]:
        ld = replace_once(ld, before, after)
    (OUT / "linker.ld").write_text(ld)


def sdk_checks():
    # Use the SDK's own validation and packager. LLVM lld reports heap size in the
    # ELF symbol table. The additional SRAM section is checked against Flash below.
    sdk = Path("sdk/Build.ps1").read_text()

    def section(first, following):
        return sdk[sdk.index(first) : sdk.index(following, sdk.index(first))]

    checks = section("$utf8 =", "# Invalidate stale")
    checks = checks.replace("llvm-nm.exe", "llvm-nm").replace("llvm-objcopy.exe", "llvm-objcopy")
    checks = checks.replace(
        section("    if ($map -cnotmatch", "    if ($heapBytes -lt"),
        "    $heapBytes = $info['_MALLOC_SIZE'].address\n",
    )
    checks = checks.replace("text|data|bss|ram0_data", "text|data|bss|ear_tables|ram0_data")
    checks = checks.replace(
        "elseif ($name -cne '.boot_info')",
        "elseif ($name -cne '.boot_info' -and $name -cne '.ear_tables')",
    )
    script = (
        """$ErrorActionPreference="Stop"
$root=(Get-Location).Path
$build=(Resolve-Path "build/fm1").Path
$bin=$env:PI32_BIN
$sdk=(Resolve-Path sdk).Path
"""
        + f'$firmwareProduct="{PRODUCT}"\n'
        + checks
    )
    script += section("$synth = Get-Content", "foreach ($file in $manifest.files")
    script += section("$variant = [pscustomobject]", "$include = @")
    script += section("$extra = @('groove_sequence_render'", "[IO.Directory]::CreateDirectory")
    (OUT / "package.ps1").write_text(script + "\nTest-Firmware\nPackage-Firmware\n")
    return re.findall(r"'(\w+)'", section("$required = @(", "foreach ($name in $required)"))


def run(tool, *args):
    subprocess.run([BIN / tool, *args], cwd=ROOT, check=True)


def compile_objects(sources):
    # Link the lesson units together first so only their read-only data moves
    # into SRAM. The audio interrupt and the SDK always keep their own sections.
    objects, lessons = [], []
    includes = [
        "sdk/include",
        "sdk/include/libc",
        "app/synth",
        "sdk/config",
        "app",
        "app/board",
        "app/hearkey",
    ]
    for i, src in enumerate([*sources, OUT / "build_identity.c", Path("tools/unpack.c")]):
        if src.name in ("screen.c", "fm_factory.c"):
            src = OUT / src.name
        obj = OUT / f"{i}_{src.stem}.o"
        run(
            "clang",
            "-mcpu=r3",
            "-mllvm",
            "-pi32v2-large-program",
            "-fms-extensions",
            "-D__GCC_PI32V2__",
            "-DHEARKEY_SHORT_COURSE",
            "-Wno-implicit-function-declaration",
            "-Oz",
            "-fno-jump-tables",
            "-flto",
            "-fno-unwind-tables",
            "-fno-asynchronous-unwind-tables",
            "-fwrapv",
            "-fno-fast-math",
            "-ffp-contract=off",
            "-ffunction-sections",
            "-fdata-sections",
            *["-I" + p for p in includes],
            "-c",
            src,
            "-o",
            obj,
        )
        group = lessons if src.parent.name == "hearkey" and src.name != "cues.c" else objects
        group.append(obj)
    run("ld.lld", "-r", "-o", OUT / "bundle.o", *lessons, *LTO)
    sections = subprocess.check_output([BIN / "llvm-objdump", "-h", OUT / "bundle.o"], text=True)
    names = re.findall(r"^\s*\d+\s+(\.rodata\S*)\s+", sections, re.M)
    run(
        "llvm-objcopy",
        *["--rename-section=" + n + "=.ear_data" + n for n in names],
        OUT / "bundle.o",
        OUT / "packed.o",
    )
    return [*objects, OUT / "packed.o"]


def link(objects, required, image):
    (OUT / "table_image.bin").write_bytes(image)
    (OUT / "table_image.s").write_text(
        '.section .ear_image,"a",@progbits\n.global ear_image\near_image:\n.incbin "table_image.bin"\n'
    )
    subprocess.run(
        [BIN / "clang", "-mcpu=r3", "-c", "table_image.s", "-o", "table_image.o"], cwd=OUT, check=True
    )
    # Retain the project loader at link time even when lesson mode blocks
    # external project changes. Dropping this entry breaks FM-1 startup.
    run(
        "ld.lld",
        "-o",
        OUT / "sdk.elf",
        *objects,
        OUT / "table_image.o",
        "--start-group",
        "--whole-archive",
        "sdk/lib/libfm1_engine.a",
        "--no-whole-archive",
        "sdk/lib/libc.a",
        "sdk/lib/libcompiler_rt.a",
        "--end-group",
        "--gc-sections",
        *LTO,
        "-T",
        OUT / "linker.ld",
        "-Map=" + str(OUT / "sdk.map"),
        *["--undefined=" + name for name in [*required, "groove_project_load_slot"]],
    )
    run("llvm-objcopy", "-O", "binary", "-j", ".ear_tables", OUT / "sdk.elf", OUT / "linked_tables.bin")
    return (OUT / "linked_tables.bin").read_bytes()


def pack(objects, required):
    # Keep the image last so its length cannot change addresses in the tables.
    tables = link(objects, required, b"\0")
    stream = zlib.compress(tables, 9, wbits=-15)
    # Leave the VM, Bluetooth settings and user sectors at their original addresses.
    sizes = subprocess.check_output([BIN / "llvm-size", "-A", OUT / "sdk.elf"], text=True)
    used = sum(int(s) for s in re.findall(r"^\.(?:text|ram0_data|cache_ram_data)\s+(\d+)", sizes, re.M))
    room = VM_START - 16384 - 288 - 383 - 64 - used
    final = link(objects, required, stream.ljust(room - 1024, b"\xff"))
    if not tables or final != tables or zlib.decompress(stream, -15) != final:
        raise ValueError("Startup data changed during the final link")
    subprocess.run(
        [os.environ.get("PWSH", "pwsh"), "-NoProfile", "-NonInteractive", "-File", OUT / "package.ps1"],
        env=dict(os.environ, PI32_BIN=str(BIN)),
        check=True,
    )
    layout = json.loads((OUT / "package-report.json").read_bytes())
    if (
        not layout["fits"]
        or layout["VM_START_ADDR"] != VM_START
        or layout["USER_RESERVED_START"] != 507904
    ):
        raise ValueError("The installed flash layout would change")
    return (OUT / "generated/FM1_OFFICIAL_OPEN.fwsc").read_bytes()


def installer(identity, firmware):
    loader = digest(Path("sdk/tools/pack/ota.bin").read_bytes())

    def package(data, product, profile, version, build_id):
        return dict(
            schema=1,
            product=product,
            profile=profile,
            family=7,
            release_version=version,
            build_id=build_id,
            sha256=digest(data),
            bytes=len(data),
            loader_sha256=loader,
            data=base64.b64encode(data).decode(),
        )

    stock = Path("sdk/firmware/FM-1_015.fwsc").read_bytes()
    meta = package(firmware, PRODUCT, "dx7", VERSION, identity)
    meta["hardware_validated"] = False
    meta["stock"] = dict(
        package(stock, "FM-1_015", "M-VAVE Original V15", "V15", digest(stock)), kind="stock"
    )
    page = installer_page(assemble_page(compile_firmware(False), False))
    page = replace_once(
        page,
        "const FM1_PACKAGE = null;",
        "const FM1_PACKAGE = " + json.dumps(meta, separators=(",", ":")) + ";",
    )
    page = replace_once(page, 'href="' + SOURCE_URL + '"', f'href="{SOURCE_URL}/tree/v{VERSION}"')
    page = replace_once(page, ".navigation-row, #device-sync-status", "#device-sync-status")
    (ROOT / "build/HearKey-1-Installer.html").write_text(page, encoding="utf-8")


def main():
    os.chdir(ROOT)
    (OUT / "generated").mkdir(parents=True, exist_ok=True)
    identity, sources = check_sources()
    prepare_tables()
    linker_script()
    required = sdk_checks()
    firmware = pack(compile_objects(sources), required)
    installer(identity, firmware)
    print(f"HearKey-1 {VERSION} / {digest(firmware)}")


if __name__ == "__main__":
    main()
