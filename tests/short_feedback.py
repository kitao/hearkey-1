"""Measure feedback separately from simultaneous instrument sounds in the study."""
from array import array
import asyncio
import base64
import hashlib
import json
import math
from pathlib import Path
from statistics import median
import sys
from tempfile import TemporaryDirectory

from playwright.async_api import async_playwright
from listening import PLAY
from page_test import METER, ROOT, WIDE, check_workbench
from short_page import PAGE, RECORDS

sys.path.insert(0, str(ROOT / "tools"))
import build_web


def instrument_page(folder):
    """Make a disposable second Workbench with only the cue addition omitted."""
    source = Path("app/audio_output.c")
    muted = folder / source.name
    muted.write_text(build_web.replace_once(source.read_text(), "    cue_mix(output);", ""))
    sources = build_web.firmware_sources()
    sources[sources.index(source)] = muted
    wasm = build_web.compile_firmware(False, short=True, sources=sources, output=folder / "keys.wasm")
    page = folder / "keys.html"
    page.write_text(build_web.assemble_page(wasm, False, short=True))
    return page


def level(samples, start, duration=220):
    block = samples[2 * round(start * 44.1):2 * round((start + duration) * 44.1)]
    assert len(block) >= duration * 88 - 2
    power = sum(x * x for x in block) / len(block)
    return round(10 * math.log10(max(power, 1e-14)), 2)


async def isolate(pages, events, start, label):
    mix, ref = await asyncio.gather(*(p.evaluate(PLAY, [events, "float", start]) for p in pages))
    assert mix["screens"] == ref["screens"] and label in mix["screens"][-1][2], events[:3]
    assert all(r["master"] == 35 and not r["clipped"] for r in (mix, ref))
    both, instruments = [array("f", base64.b64decode(r["pcm"])) for r in (mix, ref)]
    assert len(both) == len(instruments)
    return both, instruments, array("f", (a - b for a, b in zip(both, instruments)))


async def bells(pages):
    rows = []
    for line in (RECORDS.parent / "opening-sounds.txt").read_text().splitlines():
        lesson, seed, program, pitch, key = map(int, line.split())
        route = [[lesson, "lesson", seed], [3080, "music", program], [4940, "down", key],
                 [5200, "up", key], [5200, "right", 0], [5450, "stop", 0]]
        mix, piano, cue = await isolate(pages, route, 3000, "\x07")
        assert not any(cue[:2 * round(1940 * 44.1)]) and not any(cue[2 * round(2300 * 44.1):])
        row = dict(lesson=lesson, seed=seed, program=program, pitch=pitch,
                   question=level(mix, 80), key=level(piano, 1940), sum=level(mix, 1940),
                   chime=level(cue, 1940))
        for i, offset in enumerate((40, 160), 1):
            bell = level(cue, 1940 + offset, 80)
            key_level = level(piano, 1940 + offset, 80)
            row[f"bell{i}"] = bell
            row[f"key{i}"] = key_level
            assert -2 <= bell - key_level <= 6, row
        assert -2 <= row["chime"] - row["key"] <= 2, row
        rows.append(row)
    assert len({(r["lesson"], r["program"], r["pitch"]) for r in rows}) == 51
    for k in ("question", "key", "chime", "sum", "bell1", "key1", "bell2", "key2"):
        print(k, median(r[k] for r in rows))
    return rows


async def interruptions(pages):
    rapid = [[at, kind, i % 3 + 1] for i, t in enumerate(range(5250, 5610, 50))
             for at, kind in ((t, "down"), (t + 30, "up"))]
    tests = {"alone": [], "extra": [[5310, "down", 1], [5410, "up", 1],
                                    [5460, "down", 2], [5560, "up", 2]],
             "rapid": rapid, "skip": [[4990, "button", 12]], "home": [[4990, "button", 8]]}
    results = {}
    opening = json.loads((RECORDS.parent / "first.jsonl").read_text().splitlines()[0])
    first_key = next(key for _, event, key in opening if event == "down")
    for key, verdict in ((0, "wrong"), (first_key, "right")):
        for name, extra in tests.items():
            events = [opening[0], [4940, "down", key], [4970, "up", key],
                      [4980, verdict, 0], *extra, [5900, "stop", 0]]
            _, piano, cue = await isolate(pages, events, 4900, "\x07" if key else "Wrong note")
            windows = [(80, 80), (200, 80)] if key else [(400, 120), (570, 120)]
            levels = [level(cue, t, span) for t, span in windows]
            keys = [level(piano, t, span) for t, span in windows]
            results[verdict + "_" + name] = dict(cue=levels, keys=keys)
            if key and name == "home":
                assert not any(cue[2 * round(120 * 44.1):]), "HOME must stop the chime"
                continue
            if not key:
                assert not any(cue[:2 * round(380 * 44.1)])
                assert not any(cue[2 * round(710 * 44.1):])
                if name in ("extra", "rapid"):
                    assert all(v >= k - 1 for v, k in zip(levels, keys)), (name, levels, keys)
            normal = results[verdict + "_alone"]["cue"]
            assert all(-32 < v < -23 and abs(v - ref) < 1.1 for v, ref in zip(levels, normal)), results
            print(verdict, name, levels, keys)
    return results


async def endings(pages):
    complete = json.loads((RECORDS.parent / "first.jsonl").read_text().splitlines()[0])
    complete.insert(-1, [complete[-2][0] + 50, "complete", 0])
    failed = [[1, "lesson", 30]]
    for t in (3500, 10960, 18420):
        failed.extend([[t, "down", 0], [t + 160, "up", 0], [t + 175, "wrong", 0]])
    failed.extend([[23600, "failed", 0], [23800, "stop", 0]])
    result = {}
    for name, route, start in (("complete", complete, complete[-3][0] - 1200), ("failed", failed, 18200)):
        _, _, cue = await isolate(pages, route, start, "Lesson " + name)
        active = [t for t in range(900, int(len(cue) / 88.2) - 5, 5) if level(cue, t, 5) > -80]
        result[name] = level(cue, active[0], active[-1] + 5 - active[0])
        assert -27 < result[name] < -22, result
    assert abs(result["complete"] - result["failed"]) < 1.5, result
    print(result)
    return result


async def main(reference):
    check_workbench(PAGE)
    digest = hashlib.sha256(PAGE.read_bytes()).hexdigest()
    print(digest)
    async with async_playwright() as driver:
        browser = await driver.chromium.launch()
        context = await browser.new_context(**WIDE)
        await context.add_init_script(METER)
        pages = []
        for path in (PAGE, reference):
            page = await context.new_page()
            await page.goto(path.as_uri())
            await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
            pages.append(page)
        report = dict(interruptions=await interruptions(pages), endings=await endings(pages),
                      bells=await bells(pages))
        await browser.close()
    assert digest == hashlib.sha256(PAGE.read_bytes()).hexdigest()
    folder = RECORDS.parent / digest
    folder.mkdir(exist_ok=True)
    (folder / "feedback.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    with TemporaryDirectory() as directory:
        asyncio.run(main(instrument_page(Path(directory))))
