"""Build the public introduction, the manufacturer's Workbench and its source together."""
import html
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from build_web import SOURCE_URL

ROOT = Path(__file__).resolve().parents[1]
DIST = ROOT / "dist"
SOURCE_LINK = "https://kitao.dev/hearkey-1/source.zip"


def read(path):
    file = ROOT / path
    if file.resolve() != file or not file.is_file():
        raise ValueError(f"Not a regular project file: {path}")
    return file.read_bytes()


def installation():
    return read("README.md").decode().split("## Install on the FM-1\n\n")[1].split("\n## ", 1)[0].strip()


def introduction():
    parts = read("README.md").decode().split("\n\n")
    description, = (p for p in parts if p.startswith("HearKey-1 is "))
    badges, = (p for p in parts if p.startswith('<div class="badges"'))
    if len(re.findall(r'<a href="https://', badges)) != 3 or re.search(
            r'<(?!/?(?:div|a|img)\b)|\bon\w+\s*=|(?:href|src)="(?!https://)', badges, re.I):
        raise ValueError("Review the support links in README.md")

    # Only the short installation section is shared with the README.
    text = html.escape(installation())
    toolchain, = re.findall(r"\[JieLi 2.5.3\]\((https://[^)]+)\)", text)
    text = re.sub(r"\*\*(.*?)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"\[(.*?)\]\((https://[^)]+)\)", r'<a href="\2">\1</a>', text)
    warning, steps, recovery = text.replace(SOURCE_LINK, "source.zip").split("\n\n")
    items = []
    for n, line in enumerate(steps.splitlines(), 1):
        if not line.startswith(f"{n}. "):
            raise ValueError("Expected numbered installation steps")
        items.append(f"<li>{line.split('. ', 1)[1]}</li>")
    page = read("site/index.html").decode()
    for key, value in {
        "description": html.escape(description),
        "badges": badges,
        "toolchain": toolchain,
        "installation": f"<p>{warning}</p><ol>{''.join(items)}</ol><p>{recovery}</p>",
    }.items():
        page = page.replace("{{" + key + "}}", value)
    if "{{" in page:
        raise ValueError("Unfilled introduction template")
    return page


def source_files():
    # Keep history, local tools, private instructions and review data out of the archive.
    yield from ("LICENSE.md", "THIRD_PARTY.md", "build.bat", "tools/build_web.py",
                "tools/Build-Web.ps1", "tools/Generate-Factory-DX7.mjs", "sdk/manifest.json")
    for name in json.loads(read("sdk/manifest.json"))["files"]:
        if not name.startswith("sdk/"):
            raise ValueError(name)
        yield name
    for folder in ("app", "web", "third_party/synth"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix in {".c", ".S", ".h", ".inc", ".js", ".css", ".in"}:
                yield path.relative_to(ROOT).as_posix()


def build(output):
    (output / "app").mkdir(parents=True)
    for name in ("style.css", "language.js", "favicon.svg"):
        (output / name).write_bytes(read("site/" + name))
    (output.parent / "_headers").write_bytes(read("site/_headers"))
    (output / "panel.png").write_bytes(read("curriculum/panel.png"))
    (output / "index.html").write_text(introduction(), encoding="utf-8")
    for name in ("LICENSE", "THIRD_PARTY"):
        (output / (name + ".txt")).write_bytes(read(name + ".md"))

    # Compile from the exact files in the download. Do not overwrite a reviewed local page.
    with TemporaryDirectory(dir=ROOT / "build") as work:
        with ZipFile(output / "source.zip", "w") as archive:
            instructions = read("curriculum/build.md").decode()
            browser = instructions.split("## Run it in a browser\n", 1)[1].split("\n## ", 1)[0]
            guide = ("# HearKey-1\n\n## Install on the FM-1\n\n" + installation() +
                     "\n\n## Run it in a browser\n" + browser +
                     f"\nOn kitao.dev the Workbench source link points to {SOURCE_LINK}.\n")
            launcher = read("tools/Build-Installer.cmd").decode().splitlines()
            archive.writestr(ZipInfo("hearkey-1/Build-Installer.cmd"),
                             "\r\n".join(launcher) + "\r\n", compress_type=ZIP_DEFLATED)
            archive.writestr(ZipInfo("hearkey-1/README.md"), guide, compress_type=ZIP_DEFLATED)
            for name in sorted(source_files()):
                info = ZipInfo("hearkey-1/" + name)
                content = read(name)
                if name == "build.bat":
                    # Use Windows line endings in the ZIP regardless of the Git checkout.
                    content = content.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
                archive.writestr(info, content, compress_type=ZIP_DEFLATED)
            archive.extractall(work)
        project = Path(work) / "hearkey-1"
        subprocess.run([sys.executable, "-B", "tools/build_web.py"], cwd=project, check=True)
        page = (project / "build/hearkey-1.html").read_bytes()
    link = f'href="{SOURCE_URL}"'.encode()
    if page.count(link) != 1:
        raise ValueError("Missing or ambiguous Workbench source link")
    (output / "app/index.html").write_bytes(page.replace(link, f'href="{SOURCE_LINK}"'.encode()))


def main():
    os.chdir(ROOT)
    Path("build").mkdir(exist_ok=True)
    with TemporaryDirectory(dir=ROOT / "build") as staging:
        target = Path(staging) / "dist"
        build(target / "hearkey-1")
        if DIST.is_symlink():
            raise ValueError("dist must not be a symlink")
        if DIST.exists():
            shutil.rmtree(DIST)
        target.rename(DIST)
    print("Built dist/hearkey-1/")


if __name__ == "__main__":
    main()
