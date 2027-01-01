"""Measure six complete lessons and, with --course, every opening, without saving recordings."""
import asyncio
import base64
import hashlib
import json
import sys

from playwright.async_api import async_playwright
from listening import connect_lcd, play
from page_test import METER, WIDE, check_workbench
from short_page import LESSONS, PAGE, RECORDS


async def measure(browser):
    context = await browser.new_context(**WIDE)
    await context.add_init_script(METER)
    page = await context.new_page()
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    gestures = (RECORDS.parent / "first.jsonl").read_text().splitlines()
    assert len(gestures) == 6
    for lesson, row in enumerate(gestures, 1):
        events = json.loads(row)
        # Sample the result again after the next LCD update, as in listening.py.
        onset, label, _ = events[-2]
        assert label == "complete"
        events.insert(-1, [onset + 40, label, 0])
        trace, _ = await play(page, events, False, 0)
        assert trace["lesson"] == lesson and trace["master"] == 35 and not trace["clipped"]
        assert "Lesson complete" in trace["screens"][-1][2], trace["screens"][-2:]
        answers = [text for _, kind, text in trace["screens"] if kind == "right"]
        assert len(answers) == 12 and all("Correct" not in t and t.count("\x07") == 1 for t in answers)
        starts = [time for time, kind, _ in events if kind == "music"]
        assert len(starts) == 12
        # Check the chord attacks in the audio itself, including questions 2–12.
        levels = trace["levels"]
        for number, onset in enumerate(starts, 1):
            beat = 750 if number == 1 else 480
            for beats_before in (4, 3, 2):
                start = (onset - beats_before * beat) // 20
                assert max(levels[start:start + 8]) > -45, (lesson, number, beats_before)
        # Measure the same windows on either side of the eighth success.
        windows = [levels[(t + 19) // 20:(t + 1460) // 20] for t in starts]
        assert all(max(window) > -60 for window in windows)
        print(lesson, "peak", round(trace["peak"], 3), "clipped", trace["clipped"],
              "question peaks (dBFS)", [max(window) for window in windows])
    await context.close()


async def openings(browser, sessions, folder):
    """Measure each new topic in context. Keep measurements only. No recordings are written."""
    context = await browser.new_context(**WIDE)
    await context.add_init_script(METER)
    page = await context.new_page()
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    await connect_lcd(page)
    while sessions:
        events = sessions.pop()
        n = events[0][0]
        # Inspect the live panel as well as the moment after playback.
        events = [step for e in events for step in
                  ([e, [e[0] + 180, "playing", 0]] if e[1] == "music" else [e])]
        trace, _ = await play(page, events, False, 0, review=True)
        for i, (pos, lamps, png) in enumerate(trace.pop("images")):
            pixels = base64.b64decode(png)
            assert int.from_bytes(pixels[16:20], "big") == int.from_bytes(pixels[20:24], "big") == 240
            trace["screens"][i].extend([pos, lamps, hashlib.sha256(pixels).hexdigest()])
        trace.pop("levels")
        (folder / f"{n}.json").write_text(json.dumps(trace))
        if not len(sessions) % 30:
            print(len(sessions), "openings left", flush=True)
    await context.close()


async def course(browser, digest):
    folder = RECORDS.parent / digest
    folder.mkdir(exist_ok=True)
    sessions = [json.loads(line) for line in (RECORDS.parent / "openings.jsonl").read_text().splitlines()]
    assert [s[0][0] for s in sessions] == list(range(1, LESSONS + 1))
    sessions.reverse()
    await asyncio.gather(*(openings(browser, sessions, folder) for _ in range(4)))
    verify(folder)


def verify(folder):
    """Require the two panel runs and the Workbench to cover the same whole course."""
    root = folder.parent
    panel = (root / "boundaries.tsv").read_text()
    assert panel == (root / "scanner/boundaries.tsv").read_text(), "input paths disagree"
    header, *rows = panel.splitlines()
    assert [int(row.split()[0]) for row in rows] == list(range(1, LESSONS + 1)), "missing lesson"
    assert sum(int(row.split()[1]) for row in rows) == 2412, "missing response"
    for row in rows:
        fields = dict(zip(header.split(), map(int, row.split()), strict=True))
        assert fields["copied_by_instrument"] + fields["by_cadence"] == fields["responses"], row
    gestures = (root / "openings.jsonl").read_text().splitlines()
    assert len(gestures) == LESSONS
    report = [header + "\tweb_passages\tweb_misses\tweb_corrections\tweb_peak\tclipped_samples"]
    for n, row in enumerate(rows, 1):
        trace = json.loads((folder / f"{n}.json").read_text())
        assert trace["lesson"] == n and trace["master"] == 35 and not trace["clipped"], n
        assert 0.01 < trace["peak"] < 1, n
        events = json.loads(gestures[n - 1])
        assert events == [e for e in trace["events"] if e[1] != "playing"], n
        labels = [s[1] for s in trace["screens"]]
        passage = ["playing", "end"]
        success = passage + (["part", *passage] if int(row.split()[1]) > 12 else []) + ["right"]
        assert labels == ["opening", *success, *passage, "wrong", "correction", *success], (n, labels)
        for _, kind, text, _, lamps, pixels in trace["screens"]:
            if kind == "opening" and events[1][0] > 400:
                assert "Listen first" not in text and "Answer anytime" not in text, (n, text)
                assert not lamps and "\x06" not in text and "PLAY Skip" in text, (n, text)
            if kind == "playing":
                picture = (pixels, lamps)
            if kind == "end":
                assert (pixels, lamps) == picture, (n, "changed panel while listening")
                assert "\x07" not in text and "\x06" in text and "\x0b" not in text, (n, text)
                assert "SEL Reference" in text and len(lamps) in (0, 3), (n, text)
                assert not any(s in text for s in ("Answer anytime", "Your turn", "Play the", "Do Mi Sol")), (n, text)
                if len(lamps) == 3:
                    assert "C E G" in text, (n, text)
            if kind == "wrong":
                assert "Wrong note" in text and "Answer" not in text, (n, text)
            if kind == "correction":
                assert "Wrong note Answer " in text and "\x06" not in text, (n, text)
            if kind in ("part", "right"):
                assert "Play 1 note" not in text and "Play 2 notes" not in text, (n, text)
                assert "Correct" not in text and "\x06" not in text and "\x07" in text and " next" not in text, (n, text)
        counts = [labels.count(kind) for kind in ("playing", "wrong", "correction")]
        report.append("\t".join(map(str, (row, *counts, trace["peak"], trace["clipped"]))))
    (folder / "coverage.tsv").write_text("\n".join(report) + "\n")
    print(LESSONS, "openings measured at MASTER 35")


async def main():
    check_workbench(PAGE)
    digest = hashlib.sha256(PAGE.read_bytes()).hexdigest()
    print(digest)
    async with async_playwright() as driver:
        browser = await driver.chromium.launch()
        await measure(browser)
        if "--course" in sys.argv:
            await course(browser, digest)
        await browser.close()
    assert digest == hashlib.sha256(PAGE.read_bytes()).hexdigest()


if __name__ == "__main__":
    asyncio.run(main())
