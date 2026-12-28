"""Compile the firmware for the browser and put it into the Workbench of the manufacturer.

The page is sdk/Update.html.in with the scripts of the SDK, as tools/Build-Web.ps1 makes it.
Keep the SDK intact. Only the standalone page includes the offline input aids.

Needs Python 3.10 and an activated Emscripten SDK. See curriculum/build.md.
"""
import argparse
import base64
import hashlib
import html
import json
import os
import re
from pathlib import Path
import shutil
import subprocess
import sys

OUT = Path("build")
SOURCES = ("app", "web", "third_party/synth")
# The first header of a name counts. The browser has its own sampledrum.h.
INCLUDES = ("web/engine", "web/synth", "third_party/synth", "sdk/include", "app/synth", "app")
SOURCE_URL = "https://github.com/kitao/hearkey-1"
VERSION = "0.8.0"

# The words of the Workbench that would be wrong here.
WORDS = {
    "<title>FM1 工作台</title>": "<title>HearKey-1</title>",
    "<h1>工作台</h1>": "<h1>HearKey-1</h1>",
    '<a href="#manual-panel">操作说明</a>': "",
    "浏览器未允许保存本地存档；请导出项目文件保留编辑。":
        "Unsaved changes. Reloading will lose them.",
}


def compile_firmware(trial):
    if not shutil.which("emcc"):
        sys.exit("Activate the Emscripten SDK and put emcc on PATH. See curriculum/build.md.")
    sources = [path for directory in SOURCES for path in sorted(Path(directory).rglob("*.c"))
               if "board" not in path.parts]
    wasm = OUT / ("hearkey-1-checkpoint.wasm" if trial else "hearkey-1.wasm")
    options = ["-DHEARKEY_CHECKPOINT_TRIAL"] if trial else []
    subprocess.run([
        "emcc", "-O2", "-std=c11", "-fwrapv", "-ffp-contract=off", "-DFM1_HOST_TEST",
        "-DFM1_OPEN_WEB", *options, *(f"-I{directory}" for directory in INCLUDES), *sources, "--no-entry",
        "-sSTANDALONE_WASM", "-sMALLOC=emmalloc", "-sSTACK_SIZE=131072",
        "-sINITIAL_MEMORY=4194304", "-o", wasm], check=True)
    return wasm.read_bytes()


def read(path):
    return Path(path).read_text(encoding="utf-8")


def replace_once(page, old, new):
    if page.count(old) != 1:
        sys.exit(f"sdk/Update.html.in has changed near: {old[:60]}")
    return page.replace(old, new)


def describe(firmware):
    return json.dumps({
        "schema": 1, "release_version": VERSION, "sha256": hashlib.sha256(firmware).hexdigest(),
        "sample_bank": "synthesized-demo", "data": base64.b64encode(firmware).decode()})


def assemble_page(firmware, trial, *, standalone=True):
    page = read("sdk/Update.html.in")
    for old, new in WORDS.items():
        page = replace_once(page, old, new)
    style, script = read("web/hearkey/workbench.css"), read("web/hearkey/workbench.js")
    page = replace_once(page, "<main>", f"<style>\n{style}</style>\n<main>")
    controls = dict(re.findall(r"([A-Z0-9_]+) = (\d+)", read("app/hearkey/panel.h")))
    panel = {name: int(index) for name, index in controls.items()}
    pitch = re.search(r"LOWEST_KEY = (\d+)", read("app/hearkey/music.h"))
    panel["LOWEST_KEY"] = int(pitch[1])
    colors = dict(re.findall(r"([A-Z_]+) = (0x[0-9a-fA-F]+)", read("app/hearkey/canvas.h")))
    panel["COLORS"] = {name: int(colors[name], 16) for name in ("QUIET", "ACCENT", "CAUTION", "PITCH")}
    panel["TRIAL"] = trial
    sdk = read("sdk/Simulator.js")
    caption = ""
    aids = ""
    if standalone:
        caption = ("Computer keys use US positions. Space plays. Esc returns home. "
                   "After Tab, Enter or Space uses the focused control. Drag or scroll a knob.")
        codes = re.search(r"const keyCodes=\[([^\]]+)\]", sdk)
        keys = re.findall(r"'(\w+)'", codes[1])
        aids = replace_once(read("web/hearkey/standalone.js"), "/*KEYS*/", json.dumps(keys))
    page = replace_once(page, "<span>旋钮可拖动或滚轮调节，LCD 数值可点击编辑。</span>",
                        f"<span>{caption}</span>" if caption else "")
    script = replace_once(script, "/*STANDALONE*/", aids)
    script = replace_once(script, "/*PANEL*/", json.dumps(panel))
    simulator = sdk + "\n" + script
    if trial:
        page = replace_once(page, "<title>HearKey-1</title>", "<title>HearKey-1 checkpoint trial</title>")
        page = replace_once(page, '<div class="performance-stage">',
                            '<div class="performance-stage"><p>Checkpoint trial · '
                            'Six right answers save the first half. Three hearts per half. '
                            'Progress stays separate.</p>')
    storage = replace_once(read("web/hearkey/storage.js"), "/*PREFIX*/",
                           json.dumps("hearkey.checkpoint." if trial else ""))
    simulator = replace_once(storage, "/*WORKBENCH*/", simulator)

    # Boot awaits the SDK integrity check. Install the seed provider in the same script task.

    parts = {
        "SOURCE_URL": SOURCE_URL,
        "NOTICES": html.escape(read("LICENSE.md") + "\n\n" + read("THIRD_PARTY.md")),
        "I18N": read("sdk/I18n.js"),
        "PAYLOAD": "const FM1_PACKAGE = null;",  # Nothing to install on an instrument.
        "SCRIPT": read("sdk/WebUpdate.js"),
        "SIMULATOR": f"const FM1_SIMULATOR = {describe(firmware)};",
        "SIM_SCRIPT": simulator,
        "SAMPLE_SCRIPT": read("sdk/Samples.js"),
    }
    for name, content in parts.items():
        page = replace_once(page, f"/*FM1_{name}*/", content)
    return page


if __name__ == "__main__":
    os.chdir(Path(__file__).resolve().parents[1])
    OUT.mkdir(exist_ok=True)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--checkpoint", action="store_true", help="Build the separate three-lesson trial")
    trial = parser.parse_args().checkpoint
    page = OUT / ("hearkey-1-checkpoint.html" if trial else "hearkey-1.html")
    page.write_text(assemble_page(compile_firmware(trial), trial), encoding="utf-8")
    print(page)
