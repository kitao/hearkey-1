"""Run the matched comparison with tests/run.py opening_compare.

Keep each completed shard under its exact executable and input parameters.
A failed or interrupted shard is never counted as a result.
"""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
import os
import subprocess
import sys

BINARY = Path(sys.argv[1])
FOLDER = BINARY.parent / "comparisons" / sha256(BINARY.read_bytes()).hexdigest()
FOLDER.mkdir(parents=True, exist_ok=True)
PLANS = ("ec7c3f2e", "a4fd04c5", "87203f4c", "653f45cf", "current")
PAIRS = {5: {(0, 2), (4, 2), (4, 5), (7, 5), (2, 5)}, 7: {(7, 9), (0, 11), (9, 11)}}
# In enum Strategy order. These strategies use the actual sounding register.
HEIGHT = {3, 4, 5, 16, *range(22, 31)}
BASELINE = ((1015, 1040, 1274, 1270), (588, 588, 746, 746))


def shard(args):
    lesson, start, runs, version = args
    name = FOLDER / ("-".join(map(str, args)) + ".txt")
    data = name.read_bytes() if name.exists() else subprocess.check_output([BINARY, *map(str, args)])
    rows = [tuple(map(int, line.split())) for line in data.splitlines()]
    expected = PAIRS[5 if lesson <= 4 else 7]
    if len(rows) != len(expected) or {r[4:6] for r in rows} != expected:
        raise ValueError(f"Missing comparisons in {name}")
    if any(r[:4] != args or len(r) != 38 or not all(0 <= v <= runs for v in r[6:]) for r in rows):
        raise ValueError(f"Invalid counts in {name}")
    if not name.exists():
        temp = name.with_suffix(f".{os.getpid()}.tmp")
        temp.write_bytes(data)
        temp.replace(name)
    return rows


jobs = [(lesson, 8732000 + 5000 * lesson if runs == 5000 else 11407321, runs, version)
        for runs in (5000, 3000) for version in range(len(PLANS))
        for lesson in range(5 if version >= 3 else 3, 7)]
with ThreadPoolExecutor(max_workers=6) as pool:
    results = [row for group in pool.map(shard, jobs) for row in group]
print("Raw counts", FOLDER)
for group, runs in enumerate((5000, 3000)):
    peaks = []
    previous = {}
    without_height = {}
    for version, label in enumerate(PLANS):
        # All plans since 87203f4c share the five-degree draw.
        rows = [r for r in results if r[2] == runs and
                r[3] == (2 if version >= 3 and r[0] <= 4 else version)]
        switches = tuple(r[6 + 10] for r in rows if r[4:6] in ((4, 5), (7, 9)))
        if version == 1 and switches != BASELINE[group]:
            sys.exit(f"Earlier starts no longer reproduce the reviewed passes {switches}")
        counts = [(v, i) for row in rows for i, v in enumerate(row[6:-1])]
        blind = max(v for v, i in counts if i not in HEIGHT)
        direction = max(v for v, i in counts if i in HEIGHT)
        peaks.append((blind, direction))
        print(runs, label, "first switch", *switches, "highest without register", blind,
              "highest with register", direction)
        if version >= 2:
            counts = {r[:1] + r[4:6]: tuple(v for i, v in enumerate(r[6:-1]) if i not in HEIGHT)
                      for r in rows}
            if version == 2:
                without_height = counts
            elif version == 3 and counts != without_height:
                sys.exit("Changing the register changed a pass count without register information")
            for lesson in (5, 6):
                part = [r for r in rows if r[0] == lesson]
                coverage, = {r[-1] for r in part}
                peak = max(max(r[6:-1]) for r in part)
                print(lesson, "both registers of both notes", coverage, "highest passes", peak)
                if version > 2 and (coverage <= previous[lesson][0] or peak >= previous[lesson][1]):
                    sys.exit(f"No gain on both measures in lesson {lesson}")
                if version == 4 and 100 * peak >= 3 * runs:
                    sys.exit(f"Opening shortcut using pitch direction in lesson {lesson}")
                previous[lesson] = coverage, peak
    for index in (0, 1):
        if peaks[-1][index] >= min(row[index] for row in peaks[:2]):
            sys.exit("The earlier gains on both groups of starts were lost")
    if 100 * peaks[-1][0] >= 3 * runs:
        sys.exit("The previous opening limit was exceeded without register information")
