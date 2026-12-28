"""Locate quiet or unusually loud passages for a separate listening review.

Levels are the strongest 20 ms stereo RMS window in each excerpt. The key in a
correct answer overlaps its chime. Do not interpret that reading as a solo chime.
"""
from collections import defaultdict
from hashlib import sha256
from io import BytesIO
from itertools import groupby
import json
from pathlib import Path
from statistics import median
import sys
import wave


def review_captures(folder, measured, digest):
    """Check identity and timing of the files used for perceptual review."""
    n = measured["lesson"]
    record = (folder / f"{n}.json").read_bytes()
    digest.update(sha256(record).digest())
    trace = json.loads(record)
    samples = trace.pop("screens")
    trace["screens"] = [r[:3] for r in samples if r[1] not in ("opening", "correction")]
    assert trace == measured, n
    assert [row[1] for row in samples if row[1] not in ("end", "part")] == [
        "opening", "right", "wrong", "correction", "right"], n
    recording = (folder / f"{n}.wav").read_bytes()
    with wave.open(BytesIO(recording)) as source:
        assert source.getparams()[:3] == (2, 2, 44100)
        frames = source.getnframes()
        assert len(source.readframes(frames)) == frames * 4, n
        assert 0 <= frames - round(trace["events"][-1][0] * 44.1) < 128, n
    digest.update(sha256(recording).digest())
    previous = 0
    for i, (time, kind, labels, frame, lights) in enumerate(samples):
        assert previous < frame < frames and 0 <= frame - round(time * 44.1) < 128, (n, i)
        previous = frame
        png = (folder / f"{n}-{i}.png").read_bytes()
        assert png[:8] == b"\x89PNG\r\n\x1a\n" and png[16:24] == b"\0\0\0\xf0" * 2, (n, i)
        digest.update(sha256(png).digest())
        if kind in ("end", "part", "right"):
            assert "\x0b" in labels and len(lights) == 1, (n, i)
        if kind == "wrong":
            assert not lights and "Wrong note" in labels, n
        if kind == "correction":
            assert ("Hear the answer" in labels) != ("Hear an excerpt" in labels), n
            assert "Adds 1 question" in labels, n
    return len(samples)


ROOT = Path(__file__).resolve().parents[1]
digest = sha256((ROOT / "build/hearkey-1.html").read_bytes()).hexdigest()
directory = ROOT / "build/listening" / digest
# A test learner can change its choice of key even on an unchanged Web page.
gestures = ROOT / "build/tests/listening.jsonl"
sessions = [json.loads(line) for line in gestures.read_text().splitlines()]
assert sorted(events[0][0] for events in sessions) == list(range(1, 466))
levels = defaultdict(list)
peaks, errors, seconds = [], [], 0
delays = []
pauses = []
quiet = -60   # dBFS over a whole 20 ms window, for measuring gaps only.
if sys.argv[1:] not in ([], ["--review"]):
    sys.exit("Usage: python3 tests/listening_report.py [--review]")
captures = sha256() if sys.argv[1:] else None
images = 0
for events in sessions:
    number = events[0][0]
    trace = json.loads((directory / f"{number}.json").read_text())
    assert trace["lesson"] == number and trace["master"] == 35
    assert trace["events"] == events, f"Repeat tests/listening.py for Lesson {number}"
    assert not trace["clipped"], number
    if captures:
        images += review_captures(directory / "review", trace, captures)
    peaks.append(trace["peak"])
    seconds += trace["events"][-1][0] / 1000
    meter = trace["levels"]

    def segment(label, start, end):
        values = meter[(start + 19) // 20:end // 20]
        assert values and max(values) > -70, (number, label)
        levels[label].append((max(values), number))

    segment("Opening passage", 100, 3000)
    missed = None
    for time, tag, operand in trace["events"]:
        if tag == "music":
            start = time
            if missed is not None:
                delays.append(time - missed)
                # The correction and the next introduction count toward the delay.
                # Report the longest quiet stretch separately from that music.
                passage = meter[(missed + 19) // 20:time // 20]
                runs = groupby(passage, key=lambda level: level < quiet)
                pause = max((20 * sum(1 for _ in run) for low, run in runs if low), default=0)
                pauses.append((pause, number))
                missed = None
        if tag == "end":
            segment("Question", start, time)
        if tag == "down":
            key = time
        if tag == "wrong":
            missed = key
            segment("Wrong key", key + 20, key + 180)
            segment("First buzz", key + 360, key + 480)
            segment("Second buzz", key + 540, key + 640)
        if tag == "right":
            segment("Key and chime", key + 20, key + 260)
    for time, tag, text in trace["screens"]:
        expected = {"right": "Correct", "wrong": "Wrong note", "part": "Part ", "end": "Answer anytime"}
        if expected[tag] not in text:
            errors.append((number, tag, time))
        if tag in ("right", "part") and "Your answer" not in text:
            errors.append((number, "confirmation", time))

print(digest, "MASTER 35,", len(peaks), "sessions,", round(seconds / 60, 1), "minutes")
print("Largest absolute sample", round(max(peaks), 4), "no clipped samples")
assert len(delays) == len(peaks)
print("Wrong key to next question in ms", min(delays), median(delays), max(delays),
      "over ten seconds", sum(t > 10000 for t in delays))
longest, lesson = max(pauses)
print(f"Longest stretch below {quiet} dBFS in each delay, median",
      median(p for p, _ in pauses), f"ms, maximum {longest} ms in Lesson {lesson}")
for label, readings in levels.items():
    low, high = min(readings), max(readings)
    print(f"{label:18} {len(readings):4}   {low[0]:5.1f} (L{low[1]})"
          f"   {median(v for v, _ in readings):5.1f}   {high[0]:5.1f} (L{high[1]}) dBFS")
assert not errors, (len(errors), errors[:8])
if captures:
    print(images, "native LCD captures, recording set SHA-256", captures.hexdigest())
