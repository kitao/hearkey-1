"""Check the files served at kitao.dev/hearkey-1/ without touching a reviewed build."""
from pathlib import Path
import hashlib
import json
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import build_site
import build_web


def check_site(site):
    build_site.build(site)
    public = {p.relative_to(site.parent).as_posix() for p in site.parent.rglob("*") if p.is_file()}
    expected = {"index.html", "app/index.html", "style.css", "language.js", "favicon.svg",
                "panel.png", "LICENSE.txt", "THIRD_PARTY.txt", "source.zip"}
    assert public == {"_headers"} | {"hearkey-1/" + name for name in expected}
    page = (site / "index.html").read_text()
    assert 'href="app/"' in page and 'href="source.zip"' in page
    assert "465 lessons" in page and "465レッスン" in page
    assert page.index('href="#install"') < page.index('href="app/"')
    assert "ear training app" in page and "耳コピ練習アプリ" in page
    assert page.count("Build-Installer.cmd") == 2
    assert "FM1_PACKAGE = null;" in (site / "app/index.html").read_text()
    assert (site / "panel.png").read_bytes() == (ROOT / "curriculum/panel.png").read_bytes()
    app = (site / "app/index.html").read_bytes()
    assert app.count(build_site.SOURCE_LINK.encode()) == 1
    assert b"checkpoint trial" not in app
    reviewed = ROOT / "build/hearkey-1.html"
    if reviewed.exists():
        assert app.replace(build_site.SOURCE_LINK.encode(), build_web.SOURCE_URL.encode()) == reviewed.read_bytes()
    with ZipFile(site / "source.zip") as archive:
        names = {name.removeprefix("hearkey-1/") for name in archive.namelist()}
        assert names == {"README.md", "Build-Installer.cmd", *build_site.source_files()}
        assert all(not name.startswith(("curriculum/", "tests/", "build/", ".")) for name in names)
        assert "python3 tools/build_web.py" in archive.read("hearkey-1/README.md").decode()
        installer = archive.read("hearkey-1/Build-Installer.cmd").decode()
        assert installer.splitlines() == (ROOT / "tools/Build-Installer.cmd").read_text().splitlines()
        assert "call build.bat --package" in installer and build_site.SOURCE_LINK in installer
        assert "if errorlevel 1 goto failed" in installer
        assert "build/official-web/FM1-Official-Open-Source.html" in installer.replace(chr(92), "/")
        assert "build/official-web/FM1-Official-Open-Source.html" in archive.read("hearkey-1/tools/Build-Web.ps1").decode()
        for name, checksum in json.loads(archive.read("hearkey-1/sdk/manifest.json"))["files"].items():
            assert hashlib.sha256(archive.read("hearkey-1/" + name)).hexdigest() == checksum
        batch = archive.read("hearkey-1/build.bat")
        assert batch.splitlines() == (ROOT / "build.bat").read_bytes().splitlines()
        assert b"\n" not in batch.replace(b"\r\n", b"")
        for name in names - {"README.md", "Build-Installer.cmd", "build.bat"}:
            assert archive.read("hearkey-1/" + name) == (ROOT / name).read_bytes()
        for name in ("LICENSE", "THIRD_PARTY"):
            assert archive.read("hearkey-1/" + name + ".md") == (site / (name + ".txt")).read_bytes()


if __name__ == "__main__":
    (ROOT / "build").mkdir(exist_ok=True)
    with TemporaryDirectory(dir=ROOT / "build") as folder:
        check_site(Path(folder) / "hearkey-1")
    print("Website, Workbench and source archive passed.")
