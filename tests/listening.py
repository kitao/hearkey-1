"""Listen to Workbench sessions. Generate the gestures with tests/run.py listening first.
By default measure every session. With lesson numbers also retain their stereo WAV files.
Use --first to record both complete introductory lessons.
Use --attacks to follow a song, count chord attacks and hear a phrase in two parts.
Use --endings to measure and record both result sounds in each of three lessons.
Use --finals for the last phrases of three songs, after a late error in 452.
Use --review [lesson ...] to retain the full sound and native LCDs of measured openings.
On macOS add --clone-from SHA256 after --review to clone identical WAVs after rendering.
"""
from array import array
import asyncio
import base64
import hashlib
from io import BytesIO
import json
from math import log10
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import wave

from playwright.async_api import async_playwright
from page_test import METER, PAGE, ROOT, WIDE, check_workbench

# Use the manufacturer's own sound input to the browser audio thread, at its native rate.
# No sound reaches a speaker. The event times come from the separate, silent board run.
PLAY = """async ([events, capture, fromMs = 0, review = false]) => {
    const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const core = new FM1SimulatorCore(bytes);
    const control = (kind, index, value) => core.command({type:'control', kind, index, value});
    const c = core.c;
    const frames = c.sim_block_frames();
    const [lesson, , start] = events[0];
    const master = Number(document.querySelector('#sim-volume').value);
    control(3, 0, Math.round(master * 1023 / 100));
    c.hearkey_seed(start);  // The test board started at this clock value. Here it is zero.
    control(2, 2, Math.floor((lesson - 1) / 10));
    control(2, 0, (lesson - 1) % 10);
    control(0, 12, 1);
    control(0, 12, 0);
    const Samples = capture === 'float' ? Float32Array : Int16Array;
    const pcm = capture ? new Samples(2*(Math.ceil(events.at(-1)[0]*44.1)+frames)) : null;
    let pos=0, buffer, peak=0, clipped=0, energy=0, count=0;
    const levels=[], screens=[], images=[];
    const steps=events.slice(1);
    if (review) {
        const miss=steps.findIndex(step => step[1]==='wrong');
        steps.splice(miss+1,0,[steps[miss][0]+900,'correction']);
        steps.unshift([Math.min(400, steps[0][0]),'opening']);
    }
    for (const [time, kind, key] of steps) {
        while (pos < time*44.1) {
            const address = c.sim_render();
            if (!buffer || buffer.buffer !== c.memory.buffer)
                buffer = new Float32Array(c.memory.buffer, address, 2*frames);
            for (let i=0; i<buffer.length; i++) {
                const sample=buffer[i];
                if (pcm) pcm[2*pos+i]=capture === 'float' ? sample : Math.round(sample*32767);
                peak=Math.max(peak, Math.abs(sample));
                if (Math.abs(sample) >= 0.99999) clipped++;
                energy+=sample*sample;
                if (++count === 1764) { // 20 ms at 44.1 kHz, stereo
                    levels.push(Math.round(100*Math.log10(energy/count+1e-12))/10);
                    count=energy=0;
                }
            }
            pos+=frames;
        }
        if (kind === 'down' || kind === 'up') control(1, key, Number(kind==='down'));
        if (kind === 'button') {control(0,key,1); control(0,key,0);}
        if (['end','right','wrong','part','complete','failed','opening','correction','playing'].includes(kind)) {
            const frame=core.frame(review);
            const labels=frame.screen.targets.map(t => t.label+t.value);
            screens.push([time,kind,labels.join(' ')]);
            if (review) {
                // Deliver the recorded session's frame through the SDK's normal handler.
                // The Workbench itself paints its canvas and sets the keyboard lamps.
                window.engine.port.onmessage({data:frame});
                const lcd=document.querySelector('#sim-screen');
                const lights=Array.from(document.querySelectorAll('.piano-key.lit'), k=>+k.dataset.key);
                images.push([pos, lights, lcd.toDataURL().split(',')[1]]);
            }
        }
    }
    let digest = '';
    if (capture === 'float') {
        const first = Math.round(fromMs * 44.1);
        const raw = new Uint8Array(pcm.buffer, first * 8, (pos - first) * 8);
        let body = '';
        for (let i=0; i<raw.length; i+=16384)
            body += String.fromCharCode(...raw.subarray(i,i+16384));
        return {master, peak, clipped, screens, pcm:btoa(body)};
    }
    if (pcm) {
        const first = Math.round(fromMs * 44.1);
        const raw = new Uint8Array(pcm.buffer, first * 4, (pos - first) * 4);
        const hash = await crypto.subtle.digest('SHA-256', raw);
        digest = Array.from(new Uint8Array(hash), x => x.toString(16).padStart(2, '0')).join('');
        if (capture === true) {
            const link = document.createElement('a');
            link.href = URL.createObjectURL(new Blob([raw]));
            link.download = lesson + '.pcm';
            link.click();
            URL.revokeObjectURL(link.href);
        }
    }
    return {lesson, master, events, screens, peak, clipped, levels, ...(review ? {images} : {}), digest};
}"""


async def play(page, events, keep, begin, review=False):
    """Keep large recordings off the JSON channel. Check every original stereo sample."""
    if not keep:
        trace = await page.evaluate(PLAY, [events, False, begin, review])
        trace.pop("digest")
        return trace, None
    async with page.expect_download() as transfer:
        trace = await page.evaluate(PLAY, [events, True, begin, review])
    recording = await transfer.value
    path = await recording.path()
    data = path.read_bytes()
    await recording.delete()
    digest = trace.pop("digest")
    assert hashlib.sha256(data).hexdigest() == digest, trace["lesson"]
    return trace, data


async def connect_lcd(page):
    # Keep a reference to the SDK's own receiver. Suspend its separate live performance
    # before handing it frames from the measured performance at known sample positions.
    await page.evaluate("""() => {
        window.AudioWorkletNode = class extends AudioWorkletNode {
            constructor(...args) {super(...args); window.engine=this;}
        };
    }""")
    await page.locator('.panel-button[data-button="12"]').click()
    await page.wait_for_function("() => Boolean(window.loudness && window.engine?.port.onmessage)")
    await page.evaluate("() => engine.context.suspend()")
    size = await page.locator('#sim-screen').bounding_box()
    assert size["width"] == size["height"] == 240


def check_space(folder, pending=0):
    """Leave room for the owner's other work, including swap on the startup disk."""
    gib = 1024 ** 3
    reserve = 20 * gib
    free = shutil.disk_usage(folder).free
    if free < reserve + pending:
        raise SystemExit(f"Recording stopped with {free / gib:.1f} GiB free. "
                         "Keep 20 GiB free after recording.")


def wav_size(events, begin=0):
    # 44.1 kHz stereo, with room for the last 128-frame Workbench block.
    frames = ((events[-1][0] - begin) * 44100 + 999) // 1000
    return 44 + 4 * (frames + 128)


def write_wav(path, data, previous=None):
    stream = BytesIO()
    with wave.open(stream, "wb") as audio:
        audio.setparams((2, 2, 44100, 0, "NONE", ""))
        audio.writeframes(data)
    recording = stream.getvalue()
    source = previous / path.name if previous else None
    matching = source and source.is_file() and source.read_bytes() == recording
    if path.is_file() and (not matching or not path.samefile(source)) and path.read_bytes() == recording:
        return
    check_space(path.parent, len(recording))
    # Match the entire new recording. Each page must keep its own independent file.
    with TemporaryDirectory(dir=path.parent) as folder:
        staged = Path(folder) / path.name
        if matching:
            subprocess.run(["/bin/cp", "-c", source, staged], check=True)
            assert not staged.samefile(source)
        else:
            staged.write_bytes(recording)
        assert staged.read_bytes() == recording, path.name
        staged.replace(path)


async def record(browser, queue, out, capture, after_right=0, review=False, previous=None):
    context = await browser.new_context(**WIDE)
    await context.add_init_script(METER)
    page = await context.new_page()
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    if review:
        await connect_lcd(page)
    while queue:
        events = queue.pop()
        # A new set of gestures for the same build must not leave an old
        # recording beside a measurement from a different performance.
        wav = out / f"{events[0][0]}.wav"
        keep = capture or wav.exists()
        begin = 0
        if after_right:
            begin = [t for t, kind, _ in events if kind == "right"][after_right - 1]
        check_space(out, wav_size(events, begin) if keep else 0)
        trace, data = await play(page, events, keep, begin, review)
        if begin:
            trace["recording_start_ms"] = begin
        number = trace["lesson"]
        images = trace.pop("images", [])
        if review:
            original = [row for row in trace["screens"] if row[1] not in ("opening", "correction")]
            report = out.parent / f"{number}.json"
            measured = dict(trace, screens=original)
            if report.exists():
                assert measured == json.loads(report.read_text()), number
            assert trace["master"] == 35 and len(images) == len(trace["screens"])
            assert [r[1] for r in trace["screens"] if r[1] not in ("end", "part")] == [
                "opening", "right", "wrong", "correction", "right"]
            if not report.exists():
                report.write_text(json.dumps(measured))
            for i, (pos, lights, png) in enumerate(images):
                (out / f"{number}-{i}.png").write_bytes(base64.b64decode(png))
                trace["screens"][i].extend([pos, lights])
        if keep:
            write_wav(wav, data, previous)
        (out / f"{number}.json").write_text(json.dumps(trace))
        if not len(queue) % 25:
            print(len(queue), "left", flush=True)
    await context.close()
    assert not errors, errors


def sounding_level(path):
    """Exclude the quiet margins, especially after the shorter failure sound."""
    with wave.open(str(path)) as source:
        samples = array("h", source.readframes(source.getnframes()))
    if sys.byteorder == "big":
        samples.byteswap()
    # Use the same -70 dBFS threshold as the final quiet windows.
    threshold = 32768 * 10 ** (-70 / 20)
    start = next(i for i, v in enumerate(samples) if abs(v) > threshold) // 2
    tail = next(i for i, v in enumerate(reversed(samples)) if abs(v) > threshold) // 2
    signal = samples[2 * start:len(samples) - 2 * tail]
    return 10 * log10(sum(v * v for v in signal) / len(signal) / 32768 ** 2)


async def endings(browser, out, sessions):
    context = await browser.new_context(**WIDE)
    await context.add_init_script(METER)
    page = await context.new_page()
    await page.goto(PAGE.as_uri())
    await page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
    measured = {}
    for events in sessions:
        # The audio block may end just before the next display update. Read the
        # result two 20 ms windows later, keeping the original meter interval.
        onset, result, _ = events[-2]
        events.insert(-1, [onset + 40, result, 0])
        # Isolate the result so that the last answer does not give it away.
        check_space(out, wav_size(events, onset))
        trace, data = await play(page, events, True, onset)
        trace["recording_start_ms"] = onset
        number = trace["lesson"]
        time, label, labels = trace["screens"][-1]
        assert time == onset + 40 and label == result and "Lesson " + result in labels, (number, labels)
        assert trace["master"] == 35 and not trace["clipped"]
        levels = trace["levels"][(onset + 19) // 20:]
        assert max(levels[:20]) > -60 and max(levels[-10:]) < -70, (number, result, levels)
        wav = out / f"{number}-{result}.wav"
        write_wav(wav, data)
        measured[number, result] = sounding_level(wav)
        (out / f"{number}-{result}.json").write_text(json.dumps(trace))
        print(number, result, max(levels), "dBFS, final 200 ms", max(levels[-10:]), "dBFS")
    for n in (1, 46, 465):
        difference = measured[n, "complete"] - measured[n, "failed"]
        print(n, "difference over sounding durations", round(difference, 2), "dB")
        assert abs(difference) < 1.5, (n, difference)
    await context.close()


def check_complete(trace):
    """Compare the required answers with the gestures and the Workbench confirmations."""
    lesson = trace["lesson"]
    assert trace["master"] == 35 and not trace["clipped"]
    expected = {34: [2, 3] * 6, 71: [2] * 12, 175: [4, 3] * 12}
    played, strokes = [], 0
    for _, kind, _ in trace["events"]:
        if kind == "down":
            strokes += 1
        if kind in ("part", "right"):
            played.append(strokes)
            strokes = 0
    assert played == ([1] * 20 if lesson <= 6 else expected[lesson]) and not strokes, (lesson, played)
    answers = [(kind, text) for _, kind, text in trace["screens"] if kind in ("right", "part")]
    if lesson <= 6:
        labels = ["right"] * 4 + ["part", "right"] * 8
    else:
        labels = (["part", "right"] if lesson == 175 else ["right"]) * 12
    assert [kind for kind, _ in answers] == labels
    for count, (_, text) in zip(played, answers):
        assert "Your answer" in text and text.count("\x07") == count, (lesson, count, text)
    assert "Lesson complete" in trace["screens"][-1][2]


def check_final(trace):
    lesson = trace["lesson"]
    assert trace["master"] == 35 and not trace["clipped"]
    screens = trace["screens"]
    results = [(kind, text) for _, kind, text in screens if kind in ("wrong", "right", "part")]
    expected = ["right"] * 9 + ["wrong"] + ["right"] * 3 if lesson == 452 else ["part", "right"] * 12
    assert [kind for kind, _ in results] == expected, lesson
    if lesson == 452:
        # The missed question retains its number through the explanation.
        # The next question includes the announced return in the denominator.
        assert "Adds 1 question" in results[9][1] and "Q10/12" in results[9][1]
        assert all(f"Q{i}/13" in results[i - 1][1] for i in range(11, 14))
    counts = {452: (0, 12), 460: (6, 9), 465: (4, 12)}[lesson]
    for kind, text in results:
        if kind == "wrong":
            assert "Wrong note" in text, text
        else:
            assert "Your answer" in text and text.count("\x07") == counts[kind == "right"], text
    assert "Lesson complete" in screens[-1][2]
    assert ("Perfect" in screens[-1][2]) == (lesson != 452)


async def main(args):
    check_space(ROOT / "build")
    check_workbench()
    digest = hashlib.sha256(PAGE.read_bytes()).hexdigest()
    out = ROOT / "build/listening" / digest
    out.mkdir(parents=True, exist_ok=True)
    print(digest)
    async with async_playwright() as playwright:
        if args in (["--first"], ["--attacks"], ["--finals"]):
            route = args[0][2:]
            source = ROOT / f"build/tests/{route}.jsonl"
            runs = [json.loads(line) for line in source.read_text().splitlines()]
            lessons = {"first": list(range(1, 7)), "attacks": [34, 71, 175], "finals": [452, 460, 465]}[route]
            assert [s[0][0] for s in runs] == lessons
            (out / route).mkdir(exist_ok=True)
            for events in runs:
                onset, label, _ = events[-2]
                assert label == "complete"
                events.insert(-1, [onset + 40, label, 0])
            check_space(out, sum(wav_size(events) for events in runs))
            browser = await playwright.chromium.launch()
            await record(browser, runs, out / route, True, 9 if route == "finals" else 0)
            for lesson in lessons:
                trace = json.loads((out / route / f"{lesson}.json").read_text())
                assert trace["lesson"] == lesson
                if route == "finals":
                    check_final(trace)
                else:
                    check_complete(trace)
        elif args == ["--endings"]:
            source = ROOT / "build/tests/endings.jsonl"
            sessions = [json.loads(line) for line in source.read_text().splitlines()]
            assert len(sessions) == 6
            check_space(out, sum(wav_size(s, s[-2][0]) for s in sessions))
            browser = await playwright.chromium.launch()
            await endings(browser, out, sessions)
        else:
            review = args[:1] == ["--review"]
            previous = None
            if review:
                out = out / "review"
                out.mkdir(exist_ok=True)
                args = args[1:]
                if args[:1] == ["--clone-from"]:
                    if (sys.platform != "darwin" or len(args) < 2 or
                            not re.fullmatch("[0-9a-f]{64}", args[1]) or args[1] == digest):
                        sys.exit("Use --clone-from on macOS with a different build's full SHA-256.")
                    previous = out.parents[1] / args[1] / "review"
                    if not previous.is_dir():
                        sys.exit(f"No recordings in {previous}")
                    args = args[2:]
            numbers = set(map(int, args))
            source = ROOT / "build/tests/listening.jsonl"
            sessions = [json.loads(line) for line in source.read_text().splitlines()]
            assert len(sessions) == 465
            queue = [s for s in reversed(sessions) if not numbers or s[0][0] in numbers]
            assert queue and (not numbers or len(queue) == len(numbers))
            # Remeasuring a previously saved lesson also refreshes its WAV.
            capture = review or bool(numbers)
            check_space(out, sum(wav_size(s) for s in queue
                                 if capture or (out / f"{s[0][0]}.wav").exists()))
            browser = await playwright.chromium.launch()
            await asyncio.gather(*(record(browser, queue, out, capture,
                                           review=review, previous=previous)
                                   for _ in range(min(3, len(queue)))))
        await browser.close()
    assert hashlib.sha256(PAGE.read_bytes()).hexdigest() == digest


if __name__ == "__main__":
    asyncio.run(main(sys.argv[1:]))
