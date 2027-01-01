"""Compare the actual payloads after building the page, site and offline installer."""
from base64 import b64decode
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from build_web import VERSION


def digest(data):
    return sha256(data).hexdigest()


def payload(source, name):
    matches = re.findall(rb"const FM1_" + name + rb" = (\{[^\n]+?\});", source)
    if len(matches) != 1:
        raise ValueError(f"Expected one {name.decode()} payload")
    obj = json.loads(matches[0])
    if obj["release_version"] != VERSION or digest(b64decode(obj["data"], validate=True)) != obj["sha256"]:
        raise ValueError(f"Version or checksum mismatch for {name.decode()}")
    return obj


def main():
    build = ROOT / "build"
    site = ROOT / "dist/hearkey-1"
    fm1 = build / "fm1"
    page = (build / "hearkey-1.html").read_bytes()
    installer = (build / "HearKey-1-Installer.html").read_bytes()
    sim = payload(page, b"SIMULATOR")
    for source in (installer, (site / "instrument.js").read_bytes()):
        if payload(source, b"SIMULATOR") != sim:
            raise ValueError("The Workbench builds differ")
    if sim["sha256"] != digest((build / "hearkey-1.wasm").read_bytes()):
        raise ValueError("Stale standalone simulator")
    if f"/releases/download/v{VERSION}/HearKey-1-Installer.html" not in (site / "index.html").read_text():
        raise ValueError("Site links to another release")
    package = payload(installer, b"PACKAGE")
    if b64decode(package["data"]) != (fm1 / "generated/FM1_OFFICIAL_OPEN.fwsc").read_bytes():
        raise ValueError("Stale FM-1 package")
    if b64decode(package["stock"]["data"]) != (ROOT / "sdk/firmware/FM-1_015.fwsc").read_bytes():
        raise ValueError("Different V15 recovery image")
    report = json.loads((fm1 / "firmware-report.json").read_bytes())
    if not (report["passed"] and report["instrument_ready"] and
            report["elf_sha256"] == digest((fm1 / "sdk.elf").read_bytes()) and
            json.loads((fm1 / "package-report.json").read_bytes())["fits"]):
        raise ValueError("Failed or stale firmware checks")
    if zlib.decompress((fm1 / "table_image.bin").read_bytes(), -15) != (fm1 / "linked_tables.bin").read_bytes():
        raise ValueError("Different linked and compressed tables")
    results = build / "tests/short" / digest(page)
    with (results / "coverage.tsv").open() as data:
        lessons = [int(row["lesson"]) for row in csv.DictReader(data, delimiter="\t")]
    if lessons != list(range(1, 185)):
        raise ValueError("Missing lesson coverage for this HTML")
    for name in ("headroom", "balance", "feedback"):
        if not json.loads((results / f"{name}.json").read_bytes()):
            raise ValueError(f"Missing {name} measurements for this HTML")
    print("Page", digest(page))
    print("Installer", digest(installer))
    print("Simulator", sim["sha256"])
    print("FM-1", package["sha256"])


if __name__ == "__main__":
    main()
