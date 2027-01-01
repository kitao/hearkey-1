"""Compare the real Workbench question, key and feedback. Save levels only."""
import asyncio
import hashlib
import json
import math
from statistics import median
from playwright.async_api import async_playwright
from listening import play
from page_test import METER, WIDE, check_workbench
from short_page import LESSONS, PAGE, RECORDS


def level(trace, start, duration=220):
    """Combine stereo 20 ms RMS windows in the energy domain."""
    assert start % 20 == duration % 20 == 0
    part = trace["levels"][start // 20:(start + duration) // 20]
    assert len(part) == duration // 20
    return round(10 * math.log10(sum(10 ** (v / 10) for v in part) / len(part)), 2)


async def sample(page, row):
    lesson, seed, program, pitch, key = row
    # The wrong key is heard alone for 350 ms. Cycle the three keys so
    # each correct note also has an isolated keyboard measurement.
    other = {7: 11, 11: 14, 14: 7}[key]

    def route(k, outcome):
        return [[lesson, "lesson", seed], [3080, "music", program], [4940, "down", k],
                [5200, "up", k], [5200, outcome, 0], [6700 if outcome == "wrong" else 5800, "stop", 0]]

    wrong, _ = await play(page, route(other, "wrong"), False, 0)
    right, _ = await play(page, route(key, "right"), False, 0)
    assert all(t["master"] == 35 and not t["clipped"] for t in (wrong, right)), row
    assert "Wrong note" in wrong["screens"][0][2] and "\x07" in right["screens"][0][2], row
    assert wrong["levels"][:245] == right["levels"][:245]
    return dict(lesson=lesson, program=program, pitch=pitch, key=key, other=other,
                chord=level(right, 1580), target=level(right, 3080),
                attack=level(right, 3080, 80), body=level(right, 3080, 600),
                piano=level(wrong, 4940), piano_attack=level(wrong, 4940, 80),
                success=level(right, 4940), buzzer=level(wrong, 5300, 120),
                correction=level(wrong, 5800), peak=max(right["peak"], wrong["peak"]))


async def headroom(context, sessions):
    """Use the test page's volume as input to fresh, disconnected SDK cores."""
    page = await context.new_page()
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    await page.locator("#sim-volume").evaluate("slider => { slider.value = 100; }")
    peaks = []
    for events in sessions:
        trace, _ = await play(page, events, False, 0)
        assert trace["master"] == 100 and trace["lesson"] == events[0][0]
        peaks.append((trace["lesson"], trace["peak"], trace["clipped"]))
    await page.close()
    return peaks


async def main():
    check_workbench(PAGE)
    digest = hashlib.sha256(PAGE.read_bytes()).hexdigest()
    root = RECORDS.parent
    rows = [list(map(int, row.split())) for row in (root / "opening-sounds.txt").read_text().splitlines()]
    assert len(rows) == len({(n, p, pitch) for n, _, p, pitch, _ in rows}) == 51
    async with async_playwright() as driver:
        browser = await driver.chromium.launch()
        context = await browser.new_context(**WIDE)
        await context.add_init_script(METER)
        page = await context.new_page()
        await page.goto(PAGE.as_uri())
        await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
        results = [await sample(page, row) for row in rows]
        print("51 opening sounds measured")
        sessions = [json.loads(s) for s in (root / "openings.jsonl").read_text().splitlines()]
        assert [s[0][0] for s in sessions] == list(range(1, LESSONS + 1))
        groups = await asyncio.gather(*(headroom(context, sessions[i::4]) for i in range(4)))
        peaks = sorted(r for group in groups for r in group)
        await browser.close()
    assert digest == hashlib.sha256(PAGE.read_bytes()).hexdigest()
    piano = {r["other"]: r for r in results}
    for r in results:
        ref = piano[r["key"]]
        r["vs_key"] = round(r["target"] - ref["piano"], 2)
        r["vs_attack"] = round(r["attack"] - ref["piano_attack"], 2)
    folder = root / digest
    folder.mkdir(exist_ok=True)
    (folder / "balance.json").write_text(json.dumps(results, indent=2))
    (folder / "headroom.json").write_text(json.dumps(peaks))
    print("MASTER 100 peak", max(p for _, p, _ in peaks))
    clipped = [(lesson, count) for lesson, _, count in peaks if count]
    assert not clipped, clipped
    print(digest)
    for n in (1, 2):
        take = [r for r in results if r["lesson"] == n]
        print(n, len(take), "min median max")
        for name in ("chord", "target", "attack", "body", "piano", "success", "buzzer",
                     "correction", "vs_key", "vs_attack", "peak"):
            values = [r[name] for r in take]
            print(name, *(round(f(values), 2) for f in (min, median, max)))
    for r in results:
        assert abs(r["target"] - r["chord"]) <= 2 and r["vs_attack"] >= -2, r
        assert abs(r["correction"] - r["target"]) <= 1, r
        assert r["success"] - r["target"] <= 2 and r["buzzer"] - r["target"] <= 4, r


if __name__ == "__main__":
    asyncio.run(main())
