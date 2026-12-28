"""Prepare a shuffled, audio-only check of question and lesson feedback.

Run listening.py with --review and --endings first. Give the reviewer only the
numbered clips. Keep the key outside the clip directory until after listening.
Each clip has 1.5 seconds of original audio and two seconds of trailing silence.
"""
from hashlib import sha256
import json
from pathlib import Path
from random import SystemRandom
import wave


ROOT = Path(__file__).resolve().parents[1]
RATE = 44100
FRAMES = RATE * 3 // 2
SILENCE = bytes(2 * RATE * 4)


def extract(source, target, start_ms):
    with wave.open(str(source)) as wav:
        assert wav.getparams()[:3] == (2, 2, RATE)
        wav.setpos(start_ms * RATE // 1000)
        samples = wav.readframes(FRAMES)
    assert len(samples) == FRAMES * 4
    with wave.open(str(target), "wb") as wav:
        wav.setparams((2, 2, RATE, 0, "NONE", ""))
        # Some listeners could not hear the final pulses on very short clips.
        wav.writeframes(samples + SILENCE)
    with wave.open(str(target)) as wav:
        assert wav.readframes(FRAMES) == samples and wav.readframes(2 * RATE) == SILENCE
    return sha256(target.read_bytes()).hexdigest()


def main():
    page = sha256((ROOT / "build/hearkey-1.html").read_bytes()).hexdigest()
    source = ROOT / "build/listening" / page
    clips = []
    for number in (1, 46, 465):
        for result in ("complete", "failed"):
            clips.append((number, result, source / f"{number}-{result}.wav", 0))
    for number in (1, 2, 46, 327, 423, 465):
        trace = json.loads((source / "review" / f"{number}.json").read_text())
        assert trace["lesson"] == number and trace["master"] == 35
        events = trace["events"]
        for result in ("right", "wrong"):
            i = next(i for i, event in enumerate(events) if event[1] == result)
            down, tag, _ = events[i - 2]
            assert tag == "down"
            # Include the final keystroke and both pulses, stopping before the correction.
            clips.append((number, result, source / "review" / f"{number}.wav", down - 700))
    SystemRandom().shuffle(clips)
    out = source / "covered"
    out.mkdir()  # Preserve the order and key of an existing trial.
    key = []
    for i, (number, result, path, start) in enumerate(clips, 1):
        digest = extract(path, out / f"{i:02}.wav", start)
        key.append([i, number, result, start, digest])
    (source / "covered.json").write_text(json.dumps({"page": page, "clips": key}, indent=2))
    print(len(key), "unlabelled clips in", out)


if __name__ == "__main__":
    main()
