"""Check what readers can try, install and open from the published page."""
from html import unescape
from html.parser import HTMLParser
from pathlib import Path
import hashlib
import json
import re
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import build_site
import build_web


class Page(HTMLParser):
    def __init__(self, text):
        super().__init__()
        self.ids = []
        self.links = []
        self.feed(text)

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        if "id" in attributes:
            self.ids.append(attributes["id"])
        if tag == "a":
            self.links.append(attributes.get("href"))


def check_installation(section, url):
    connect, original, update, recovery = section.split("<h3>")
    assert Page(connect).links == ["https://open.m-vave.com/fm1-workbench", url]
    assert connect.index("USB") < connect.index("Workbench") < connect.index("HearKey-1-Installer.html")
    assert "This version is already installed" in connect
    assert "Ready to update" in update
    assert "128" in recovery

    def labels(block):
        return [unescape(label) for label in re.findall(r"<strong\b[^>]*>([^<]+)</strong\s*>", block)]

    assert labels(connect) == ["HearKey-1-Installer.html", "Device update", "Connect device"]
    assert labels(original) == ["FM-1_015", "Enable force flash and reconnect", "Force flash"]
    assert labels(update) == ["Start update"]
    assert labels(recovery) == ["Device update", "Recovery & force update", "Restore original V15",
                                "Connect device", "Install original V15"]


def check_site(site):
    build_site.build(site)
    public = {p.relative_to(site.parent).as_posix() for p in site.parent.rglob("*") if p.is_file()}
    expected = {"index.html", "style.css", "language.js", "favicon.svg", "instrument.css",
                "instrument.js", "panel.png", "LICENSE.txt", "THIRD_PARTY.txt"}
    assert public == {"_headers", "_redirects"} | {"hearkey-1/" + name for name in expected}
    text = (site / "index.html").read_text()
    page = Page(text)
    assert len(set(page.ids)) == len(page.ids)
    order = ["play", "play-heading", "instrument", "sim-screen", "installation", "links", "links-heading"]
    assert [name for name in page.ids if name in order] == order
    assert '<section id="play"' in text and 'src="instrument.js"' in text
    assert "Computer keys use US positions" not in text
    assert "preview-play" not in page.ids
    assert "Web Simulator" in text and "Webシミュレーター" in text
    assert "465 lessons" in text and "465レッスン" in text
    assert "ear training app" in text and "耳コピ練習アプリ" in text
    assert "app/" not in page.links and "source.zip" not in text
    assert not {"#install", "#installation"}.intersection(page.links)
    assert page.links[1] == build_web.SOURCE_URL  # First badge after the link to kitao.dev.
    assert "github/stars/kitao/hearkey-1?" in text
    assert "<footer" not in text
    links = text.split('<section id="links"', 1)[1].split("</section>", 1)[0]
    assert "Resources" in links and "関連リンク" in links
    assert "Credits" in links and "クレジット" in links
    assert links.count("<li>") == 3
    assert Page(links).links == [build_web.SOURCE_URL, "LICENSE.txt", "THIRD_PARTY.txt"]
    url = f"{build_web.SOURCE_URL}/releases/download/v{build_web.VERSION}/HearKey-1-Installer.html"
    readme = (ROOT / "README.md").read_text()
    assert "[▸ Website](https://kitao.dev/hearkey-1/)" in readme
    assert "(curriculum/panel.png)](https://kitao.dev/hearkey-1/)" in readme
    assert "/releases/download/" not in readme
    install = text.split('<section id="installation"', 1)[1].split("</section>", 1)[0]
    for lang in ("en", "ja"):
        section = install.split(f'<div lang="{lang}">', 1)[1].split("</div>", 1)[0]
        check_installation(section, url)
    assert page.links.count(url) == 2
    assert text.count(f"HearKey-1 {build_web.VERSION}") == 2
    assert "Build-Installer.cmd" not in text
    assert (site / "panel.png").read_bytes() == (ROOT / "curriculum/panel.png").read_bytes()
    for name in ("LICENSE", "THIRD_PARTY"):
        assert (ROOT / (name + ".md")).read_bytes() == (site / (name + ".txt")).read_bytes()

    # The panel uses the same simulator and storage as the offline Workbench.
    template = (ROOT / "sdk/Update.html.in").read_text()
    panel = re.search(r'<div id="sim-device".*?<div id="sim-keyboard".*?</div>', template, re.S)[0]
    assert panel in text
    css = (site / "instrument.css").read_text()
    for style in re.findall(r"<style>(.*?)</style>", template, re.S):
        assert style.replace(":root", "&") in css
    scripts = (site / "instrument.js").read_text()
    # The SDK owns keyboard input, including Space and Escape.
    sdk = (ROOT / "sdk/Simulator.js").read_text()
    assert "computer-keys" not in scripts and "aria-keyshortcuts" not in scripts
    assert scripts.count("window.addEventListener('keydown'") == sdk.count("window.addEventListener('keydown'")
    assert "FM1_PACKAGE = null;" in scripts and "checkpoint trial" not in scripts
    firmware = (ROOT / "build/hearkey-1.wasm").read_bytes()
    assert build_web.describe(firmware) in scripts
    manifest = json.loads((ROOT / "sdk/manifest.json").read_bytes())["files"]
    for name, checksum in manifest.items():
        data = (ROOT / name).read_bytes()
        assert hashlib.sha256(data).hexdigest() == checksum
        if name in ("sdk/Simulator.js", "sdk/WebUpdate.js", "sdk/I18n.js", "sdk/Samples.js"):
            assert data.decode() in scripts
    reviewed = ROOT / "build/hearkey-1.html"
    if reviewed.exists():
        simulator = re.search(r"const FM1_SIMULATOR = .*?;", reviewed.read_text())[0]
        assert simulator in scripts


if __name__ == "__main__":
    (ROOT / "build").mkdir(exist_ok=True)
    with TemporaryDirectory(dir=ROOT / "build") as folder:
        check_site(Path(folder) / "hearkey-1")
    print("Website, embedded Workbench, GitHub links and installer passed.")
