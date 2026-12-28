"""Publish the introduction, playable FM-1 and installation instructions on one page."""
from contextlib import chdir
import html
from pathlib import Path
import re
import shutil
from tempfile import TemporaryDirectory

from build_web import SOURCE_URL, VERSION, assemble_page, compile_firmware

ROOT = Path(__file__).resolve().parents[1]
DIST = ROOT / "dist"


def read(path):
    file = ROOT / path
    if file.resolve() != file or not file.is_file():
        raise ValueError(f"Not a regular project file: {path}")
    return file.read_bytes()


def introduction(instrument):
    parts = read("README.md").decode().split("\n\n")
    install = parts.index("## Installation")
    intro = parts[:install]
    description, = (p for p in intro if p.startswith("HearKey-1 is "))
    badges, = (p for p in intro if p.startswith('<div class="badges"'))
    if len(re.findall(r'<a href="https://', badges)) != 4 or re.search(
            r'<(?!/?(?:div|a|img)\b)|\bon\w+\s*=|(?:href|src)="(?!https://)', badges, re.I):
        raise ValueError("Review the support links in README.md")

    text = html.escape("\n\n".join(parts[install + 1:install + 4]))
    installer = f"{SOURCE_URL}/releases/download/v{VERSION}/HearKey-1-Installer.html"
    if not text.startswith(f"[Download HearKey-1 {VERSION}]({installer})"):
        raise ValueError("Check the installer version and download link in README.md")
    text = re.sub(r"\*\*(.*?)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"\[(.*?)\]\((https://[^)]+)\)", r'<a href="\2">\1</a>', text)
    warning, steps, recovery = text.split("\n\n")
    items = []
    for n, line in enumerate(steps.splitlines(), 1):
        if not line.startswith(f"{n}. "):
            raise ValueError("Expected numbered installation steps")
        items.append(f"<li>{line.split('. ', 1)[1]}</li>")
    page = read("site/index.html").decode()
    for key, value in {
        "description": html.escape(description),
        "badges": badges,
        "repository": SOURCE_URL,
        "installer": installer,
        "version": VERSION,
        "installation": f"<p>{warning}</p><ol>{''.join(items)}</ol><p>{recovery}</p>",
    }.items():
        page = page.replace("{{" + key + "}}", value)
    if page.count("{{instrument}}") != 1:
        raise ValueError("Expected one instrument")
    if "{{" in page.replace("{{instrument}}", ""):
        raise ValueError("Unfilled introduction template")
    return page.replace("{{instrument}}", instrument)


def build(output):
    output.mkdir(parents=True, exist_ok=True)
    for name in ("style.css", "language.js", "favicon.svg"):
        (output / name).write_bytes(read("site/" + name))
    for name in ("_headers", "_redirects"):
        (output.parent / name).write_bytes(read("site/" + name))
    (output / "panel.png").write_bytes(read("curriculum/panel.png"))
    for name in ("LICENSE", "THIRD_PARTY"):
        (output / (name + ".txt")).write_bytes(read(name + ".md"))

    # Keep the reviewed Workbench and its key handlers in the page's own document.
    # Scope its styles to the instrument so the SDK cannot restyle the site.
    with chdir(ROOT):
        page = assemble_page(compile_firmware(False), False, standalone=False)
    head, body = page.split("<main>")
    panel, tail = body.split("</main>")
    styles = re.findall(r"<style>(.*?)</style>", head, re.S)
    scripts = re.findall(r"<script>(.*?)</script>", tail, re.S)
    if not styles or len(scripts) != 3 or 'id="sim-screen"' not in panel:
        raise ValueError("Check the FM-1 Workbench template")
    css = "\n".join(styles).replace(":root", "&")
    (output / "instrument.css").write_text("#instrument {\n" + css + "\n}\n", encoding="utf-8")
    (output / "instrument.js").write_text("\n;\n".join(scripts), encoding="utf-8")
    (output / "index.html").write_text(introduction(panel), encoding="utf-8")


def main():
    (ROOT / "build").mkdir(exist_ok=True)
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
