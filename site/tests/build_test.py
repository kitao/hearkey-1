"""Check what readers can try, install and open from the published page."""
from html.parser import HTMLParser
from pathlib import Path
import hashlib
import json
import re
import sys
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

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


def check_installation(page, lang, url):
    def in_order(body, *items):
        offset = 0
        for item in items:
            offset = body.index(item, offset) + len(item)

    def content(element):
        return "".join(element.itertext()).strip()

    def options(step, labels):
        # Only the text shown by the installer belongs in a condition label.
        entries = step.find("dl")
        assert [child.tag for child in entries] == ["dt", "dd"] * len(labels)
        left, right = "［］" if lang == "ja" else "[]"
        assert [content(dt) for dt in entries.findall("dt")] == [left + label + right for label in labels]
        return [content(dd) for dd in entries.findall("dd")]

    section = page.split('<section id="installation"', 1)[1].split("</section>", 1)[0]
    body = section.split(f'<div lang="{lang}">', 1)[1].split("</div>", 1)[0]
    guide = ElementTree.fromstring(f"<div>{body}</div>")
    assert len(guide.findall("h2")) == 1 and "<details" not in body
    assert [el.tag for el in guide] == [
        "h2", "p", "ul", "h3", "ol", "h3", "p", "ol", "h3", "ol", "h3", "ol"
    ]
    intro, cautions = content(guide.find("p")), content(guide.find("ul"))
    assert "USB" in intro and ("シンセサイザー" if lang == "ja" else "synthesizer") in intro
    assert "V15" in cautions and "Ready to update" not in intro + cautions
    assert ("編集した音色" if lang == "ja" else "edited sounds") in cautions
    assert ("バックアップ" if lang == "ja" else "back up") in cautions
    assert all(t not in intro + cautions for t in ("Open", "MIDI", "してください"))
    assert "標準版" not in body and "機器ID" not in body
    assert not re.search(r"\bID\b|手順\s*\d|\bsteps?\s*\d", body, re.I)

    connect, backup, install, restore = guide.findall("ol")
    assert [a.get("href") for a in connect.iter("a")] == [url]
    download, usb, midi, status = connect.findall("li")
    in_order(content(download), "HearKey-1-Installer.html", "Chrome", "Edge")
    assert "USB" in content(usb)
    in_order(content(midi), "Device update", "Connect device", "MIDI")
    stock, ready, installed, failed = options(status, [
        "Different firmware detected", "Ready to update", "This version is already installed", "Not connected"
    ])
    in_order(stock, "FM-1_015", "Enable force flash and reconnect", "FM-1_015")
    exit_steps = ("タブを閉じ", "電源を切", "USB") if lang == "ja" else ("Close", "turn off", "USB")
    in_order(stock, "FM-1_015", *exit_steps)
    assert ("タブを閉じ" if lang == "ja" else "Close") in installed
    in_order(failed, "Unsupported device or firmware.", "エラー" if lang == "ja" else "error", "Connect device")
    assert not any(t in content(connect) for t in ("I have backed up", "Force flash", "Start update"))

    # Backups require a different connection. Return to Device update before writing.
    assert "Ready to update" in content(guide.findall("p")[1])
    assert content(guide).count("Connect project library") == 1
    library, save, reconnect = backup.findall("li")
    in_order(content(library), "Projects & sounds", "Connect project library")
    projects, tracks, voices, samples = options(save, [
        "Device projects", "Track sounds", "128 independent DX7 voices", "8-slot sample bank"
    ])
    in_order(projects, "Back up current project", "Load this slot")
    assert "Export track sound" in tracks
    assert "Export this group as .syx" in voices
    in_order(samples, "Read device sample bank", "Device samples read.", "Sample bank files", "Back up browser sample bank")
    in_order(content(reconnect), "Device update", "Connect device", "Ready to update")

    confirm, write = install.findall("li")
    assert "I have backed up" in content(confirm)
    assert ("すべて保存" if lang == "ja" else "saved everything") in content(confirm)
    force, update = options(write, ["FM-1_015", "Ready to update"])
    in_order(force, "Force flash", "警告" if lang == "ja" else "warning", "キャンセル" if lang == "ja" else "Cancel")
    assert "Start update" in update
    assert "USB" in content(write)
    assert [content(t) for t in write.findall(".//samp")] == [
        "HearKey-1 installed.",
        "Update incomplete",
    ]
    assert [content(t) for t in restore.findall(".//samp")] == [
        "FM-1_8960001", "Original V15 and all 128 factory voices restored.", "Update incomplete"
    ]
    controls = {content(label) for label in guide.iter("kbd")}
    assert {"Connect device", "Start update", "Force flash", "Install original V15"} <= controls
    assert not controls.intersection(content(label) for label in guide.iter("samp"))

    assert "V15" in content(guide.findall("h3")[-1])
    assert "Projects & sounds" not in content(restore)
    open_file, select_v15, reconnect, confirm = map(content, restore.findall("li"))
    in_order(open_file, "HearKey-1-Installer.html", "Chrome", "Edge", "USB")
    in_order(select_v15, "Device update", "Recovery & force update", "Restore original V15")
    in_order(reconnect, "Connect device", "MIDI")
    in_order(confirm, "FM-1_8960001", "I have backed up", "Install original V15", "Original V15 and all 128 factory voices restored")
    assert "USB" in confirm
    in_order(confirm, "Update incomplete", "I have backed up", "Install original V15", "Restore factory voices")
    in_order(content(write), "Update incomplete", "画面の案内" if lang == "ja" else "on-screen", "I have backed up")

    # Compare the same step in both languages, allowing for different word order.
    return [
        [content(label).strip("[]［］").replace("キャンセル", "Cancel") for label in step.iter(role)]
        for step in guide.iter() if step.tag in ("li", "dd", "p")
        for role in ("dt", "kbd", "samp")
    ]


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
    assert '<section id="restore"' not in text
    assert '<section id="play"' in text and 'src="instrument.js"' in text
    assert "Computer keys use US positions" not in text
    assert "preview-play" not in page.ids
    assert "Web Simulator" in text and "Webシミュレーター" in text
    assert '<meta property="og:image:alt" content="The FM-1 keyboard and display during Lesson 1" />' in text
    assert "184 lessons" in text and "184レッスン" in text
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
    assert check_installation(text, "en", url) == check_installation(text, "ja", url)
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
