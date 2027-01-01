"""Follow a whole course in a single Workbench and measure sound across transitions.

Generate each route first with build/tests/short/listening --through 0, 1 or 2.
Use the silent board's initial session seed and gestures. No page modifications,
save imports or reseeding between lessons. Keep measurements and native results.
"""
from argparse import ArgumentParser
import asyncio
from base64 import b64decode
from hashlib import sha256
import json

from playwright.async_api import async_playwright

from listening import connect_lcd
from page_test import METER, WIDE, check_workbench
from short_page import LESSONS, PAGE, RECORDS

INSTALL = """async () => {
    const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const core = new FM1SimulatorCore(bytes);
    const c = core.c;
    c.hearkey_seed(0);
    const frames = c.sim_block_frames();
    const master = Number(document.querySelector('#sim-volume').value);
    if (master !== 35 || frames !== 128) throw Error('Unexpected Workbench setup');
    const control = (kind,index,value) => core.command({type:'control',kind,index,value});
    control(3, 0, Math.round(master * 1023 / 100));
    let pos = 0, buffer;
    window.performLesson = (events) => {
        const n = events[0][2];
        const screens = [], levels = [];
        let peak = 0, clipped = 0, square = 0, size = 0, image;
        for (const [time, kind, value] of events) {
            while (pos * 10 < time * 441) {
                const addr = c.sim_render();
                if (!buffer || buffer.buffer !== c.memory.buffer || buffer.byteOffset !== addr)
                    buffer = new Float32Array(c.memory.buffer,addr,2*frames);
                for (let i=0; i<buffer.length; i++) {
                    const v=buffer[i];
                    peak=Math.max(peak,Math.abs(v));
                    if (Math.abs(v)>=0.99999) clipped++;
                    square+=v*v;
                }
                pos+=frames;
                size+=frames;
                if (size>=4410) {
                    levels.push(Math.round(10*Math.log10(square/(2*size)+1e-12)));
                    square=0;
                    size=0;
                }
            }
            if (kind==='start') {
                if (pos*10 !== time*441) throw Error('Misaligned start '+n);
                control(0,12,1);
                control(0,12,0);
            }
            if (kind==='down'||kind==='up') control(1,value,Number(kind==='down'));
            if (['down','up','music'].includes(kind)) continue;
            const frame=core.frame(true);
            window.engine.port.onmessage({data:frame});
            const text=frame.screen.targets.map(t=>t.label+t.value).join(' ');
            screens.push([time,kind,text]);
            if (kind==='stop') image=document.querySelector('#sim-screen').toDataURL().split(',')[1];
        }
        return {n,master,peak,clipped,levels,screens,image};
    };
}"""


def verify(events, result, n, route, previous_stop, sha):
    """Check the native displays and actual sound against the independent board."""
    assert result["n"] == n and result["master"] == 35
    assert result["page"] == sha
    screens = result["screens"]
    assert [[t, tag] for t, tag, _ in screens] == [
        [t, tag] for t, tag, _ in events if tag not in ("music", "down", "up")
    ]
    credits = mistakes = parts = 0
    for t, tag, text in screens:
        assert text.startswith(f"{n} "), (n, t, text)
        if tag in ("result", "stop"):
            if tag == "stop":
                assert ("Course complete" if n == LESSONS else "Lesson complete") in text
                assert ("Perfect" in text) == (mistakes == 0), (n, t, text)
            continue
        assert f" Q{credits + mistakes + 1}/{12 + mistakes} " in text, (n, t, text)
        if tag == "part":
            assert "Part 1/2" in text
            parts += 1
        if tag == "right":
            credits += 1
        if tag == "wrong":
            mistakes += 1
            assert "Wrong note" in text
        assert text.count("\x03") == credits and text.count("\x01") == 3 - mistakes, (n, t, text)
    assert credits == 12 and mistakes == int((n + route) % 3 == 0), n
    # Each level covers 35 stereo blocks, starting at the preceding stop.
    first_frame = (previous_stop * 441 + 1279) // 1280 * 128
    starts = [t for t, tag, _ in events if tag == "music"]
    ends = [t for t, tag, _ in events if tag == "end"]
    assert len(starts) == len(ends) == credits + mistakes + parts
    peaks = []
    for start, end in zip(starts, ends):
        first = (start * 441 // 10 - first_frame) // 4480 + 1
        last = (end * 441 // 10 - first_frame) // 4480
        peak = max(result["levels"][first:last])
        assert peak > -120, (n, start, end)
        peaks.append(peak)
    return len(peaks), mistakes, parts, min(peaks)


async def run(route, limit, verify_only):
    check_workbench(PAGE)
    sha = sha256(PAGE.read_bytes()).hexdigest()
    rows = (RECORDS.parent / f"through-{route}.jsonl").read_text().splitlines()
    assert len(rows) == LESSONS
    folder = RECORDS.parent / sha / f"through-{route}"
    folder.mkdir(exist_ok=True, parents=True)
    if verify_only:
        stop = 0
        totals = []
        for n, row in enumerate(rows[:limit], 1):
            events = json.loads(row)
            result = json.loads((folder / f"{n}.json").read_text())
            assert result["gestures"] == sha256(row.encode()).hexdigest()
            assert not result["clipped"] and 0.01 < result["peak"] < 1
            assert events[0][0] > stop and events[0][1:] == ["start", n]
            totals.append(verify(events, result, n, route, stop, sha))
            stop = events[-1][0]
        print(route, limit, stop, *[sum(v) for v in list(zip(*totals))[:3]], min(v[3] for v in totals))
        return
    async with async_playwright() as driver:
        browser = await driver.chromium.launch()
        context = await browser.new_context(**WIDE)
        await context.add_init_script(METER)
        page = await context.new_page()
        await page.goto(PAGE.as_uri())
        await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
        await connect_lcd(page)
        await page.evaluate(INSTALL)
        for n, row in enumerate(rows[:limit], 1):
            events = json.loads(row)
            assert events[0][1:] == ["start", n]
            result = await page.evaluate("events => performLesson(events)", events)
            image = b64decode(result.pop("image"))
            assert int.from_bytes(image[16:20], 'big') == int.from_bytes(image[20:24], 'big') == 240
            (folder / f"{n}.png").write_bytes(image)
            result["page"] = sha
            result["gestures"] = sha256(row.encode()).hexdigest()
            (folder / f"{n}.json").write_text(json.dumps(result))
            expected = "Course complete" if n == LESSONS else "Lesson complete"
            last = result["screens"][-1][2]
            assert expected in last, (n, last, result["screens"][:2])
            assert not result["clipped"] and 0.01 < result["peak"] < 1, n
            if n == 1 or n % 10 == 0 or n == limit:
                print(n, events[-1][0], last, flush=True)
        await browser.close()
    assert sha256(PAGE.read_bytes()).hexdigest() == sha


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("route", type=int, choices=range(3))
    parser.add_argument("--limit", type=int, default=LESSONS)
    parser.add_argument("--verify", action="store_true", help="Read the recorded run without playing again")
    args = parser.parse_args()
    if not 1 <= args.limit <= LESSONS:
        parser.error("Invalid lesson limit")
    asyncio.run(run(args.route, args.limit, args.verify))
