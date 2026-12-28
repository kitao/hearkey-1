"""Compare Workbench performances without saving any new audio or screenshots.

Pass an archived page prefix. A prior comparison can stand in for the WAV and
LCD files. Matching samples and frames identify the same observation, including
any concern. Judge its relevance to the current task separately.
"""
from argparse import ArgumentParser
import asyncio
from base64 import b64decode
from hashlib import sha256
import json
import re
import wave

from listening import (METER, PAGE, PLAY, ROOT, WIDE, async_playwright,
                       check_workbench, connect_lcd)


def fingerprint(obj):
    return sha256(json.dumps(obj, separators=(",", ":"), sort_keys=True).encode()).hexdigest()


def signatures(trace, audio, frames):
    return dict(events=fingerprint(trace["events"]), audio=audio, lcd=fingerprint(frames),
                screens=fingerprint(trace["screens"]), trace=fingerprint(trace))


def prior_route(folder, n):
    trace = json.loads((folder / f"{n}.json").read_bytes())
    frames = [sha256((folder / f"{n}-{i}.png").read_bytes()).hexdigest()
              for i in range(len(trace["screens"]))]
    with wave.open(str(folder / f"{n}.wav")) as f:
        assert (f.getframerate(), f.getnchannels(), f.getsampwidth()) == (44100, 2, 2)
        audio = sha256()
        while chunk := f.readframes(65536):
            audio.update(chunk)
        assert f.tell() == f.getnframes()
    return signatures(trace, audio.hexdigest(), frames)


async def measure(browser, queue, results):
    context = await browser.new_context(**WIDE, accept_downloads=False)
    await context.add_init_script(METER)
    page = await context.new_page()
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.on("download", lambda _: errors.append("Unexpected recording"))
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    await connect_lcd(page)
    while queue:
        events = queue.pop()
        n = events[0][0]
        trace = await page.evaluate(PLAY, [events, "digest", 0, True])
        assert trace["lesson"] == n and trace["master"] == 35
        assert trace["peak"] > 0 and not trace["clipped"], n
        images, audio = trace.pop("images"), trace.pop("digest")
        assert re.fullmatch("[0-9a-f]{64}", audio)
        frames = []
        for screen, (pos, lights, png) in zip(trace["screens"], images, strict=True):
            screen.extend([pos, lights])
            frames.append(sha256(b64decode(png)).hexdigest())
        assert [s[1] for s in trace["screens"] if s[1] not in ("end", "part")] == [
            "opening", "right", "wrong", "correction", "right"], n
        results[str(n)] = signatures(trace, audio, frames)
        if len(results) % 100 == 0:
            print(len(results), "measured", flush=True)
    await context.close()
    assert not errors, errors


async def compare(prefix):
    if not re.fullmatch("[0-9a-f]{8}", prefix):
        raise SystemExit("Give the first eight digits of the earlier page SHA-256.")
    check_workbench(PAGE)
    archives = ROOT / "build/review"
    old = sha256((archives / prefix / PAGE.name).read_bytes()).hexdigest()
    current = sha256(PAGE.read_bytes()).hexdigest()
    assert old.startswith(prefix) and old != current
    folder = archives / current[:8]
    assert PAGE.read_bytes() == (folder / PAGE.name).read_bytes()
    previous = archives / prefix / "performances.json"
    if previous.exists():
        report = json.loads(previous.read_bytes())
        assert report["page"] == old
        original = report["routes"]
    else:
        prior = ROOT / "build/listening" / old / "review"
        original = {str(n): prior_route(prior, n) for n in range(1, 466)}
    source = ROOT / "build/tests/listening.jsonl"
    queue = [json.loads(line) for line in source.read_text().splitlines()]
    assert [row[0][0] for row in queue] == list(range(1, 466))
    results = {}
    async with async_playwright() as playwright:
        browser = await playwright.chromium.launch()
        await asyncio.gather(*(measure(browser, queue, results) for _ in range(3)))
        await browser.close()
    assert results.keys() == original.keys() and sha256(PAGE.read_bytes()).hexdigest() == current
    delta = {field: sorted(int(n) for n, row in results.items() if row[field] != original[n][field])
             for field in results["1"]}
    report = dict(page=current, previous=old, routes=results, changed=delta)
    target = folder / "performances.json"
    if target.exists():
        assert json.loads(target.read_bytes())["routes"] == results, "Different run on the same page"
    else:
        with target.open("x") as out:
            json.dump(report, out, sort_keys=True)
    print("Opening differences only. No judgment of audibility or playability.")
    for field, numbers in delta.items():
        print(field, len(numbers), numbers)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("prefix")
    asyncio.run(compare(parser.parse_args().prefix))
