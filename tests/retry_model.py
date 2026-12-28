"""Compare restart rules under explicit assumptions, without running the synthesizer.

One question presents all its parts. A wrong answer is treated as a single
miss. Success probabilities stay constant even after correction or a retry.
An analytical exercise, not an estimate of a particular learner's ability.
"""
from collections import Counter
from functools import cache
from itertools import combinations
from math import comb, isclose
from pathlib import Path
from statistics import median
import subprocess


@cache
def section(goal, hearts, p):
    """Chance of reaching goal and expected presentations before pass or failure."""
    if not goal:
        return 1, 0
    if not hearts:
        return 0, 0
    a, b = section(goal - 1, hearts, p)
    c, d = section(goal, hearts - 1, p)
    return p*a + (1-p)*c, 1 + p*b + (1-p)*d


def first_pass_rules(keys):
    """Same independent answers and three hearts, before any section retry."""
    p = .98 ** keys
    # Three runs are possible. A miss ends the current run immediately.
    consecutive = 1 - (1 - p**12)**3
    # In a fixed set, passing with two misses leaves two uncorrected tasks.
    fixed = sum(comb(12, n) * p**(12-n) * (1-p)**n for n in range(3))
    earned, _ = section(12, 3, p)
    assert consecutive <= earned <= fixed
    return consecutive, fixed, earned


def workload(keys):
    """Independent 98% accuracy per key, with equal-length questions throughout."""
    p = .98 ** keys
    full, length = section(12, 3, p)
    half, short = section(6, 3, p)
    # Given the first half eventually succeeded, how often did it cost 0, 1 or 2 hearts?
    last = 0
    for misses in range(3):
        chance = comb(5 + misses, misses) * p**6 * (1-p)**misses / half
        passed, count = section(6, 3 - misses, p)
        last += chance * (count + (1-passed) * short / half)
    return length / full, 2 * short / half, short / half + last


def chances(weak, p):
    """First pass and cumulative chance with one retry.

    Shuffle 12 slots uniformly. Questions outside the weak skill always succeed.
    A miss returns after 3 to 5 questions, in order, as in a mixed review.
    The order of a song is immaterial when all 12 questions have equal probability.
    """
    @cache
    def halfway(queue, hearts, last):
        if len(queue) == 6:
            return {(sum(queue), hearts): 1}
        head, tail = queue[0], queue[1:]
        right = halfway(tail, hearts, max(0, last-1))
        if not head:
            return right
        outcomes = Counter({k: v*p for k, v in right.items()})
        if hearts > 1:
            for gap in (3, 4, 5):
                pos = min(len(tail), max(last, gap))
                again = tail[:pos] + (True,) + tail[pos:]
                for k, v in halfway(again, hearts-1, pos).items():
                    outcomes[k] += v * (1-p) / 3
        return outcomes

    saved = Counter()
    for slots in combinations(range(12), weak):
        queue = tuple(i in slots for i in range(12))
        for k, v in halfway(queue, 3, 0).items():
            saved[k] += v / comb(12, weak)

    passed, _ = section(weak, 3, p)
    yield passed, 1 - (1-passed)**2
    for refill in (True, False):
        first = late = 0
        for (remaining, hearts), chance in saved.items():
            fresh = section(remaining, 3, p)[0]
            win = fresh if refill else section(remaining, hearts, p)[0]
            first += chance * win
            late += chance * (1-win) * fresh
        if not refill:
            assert isclose(first, passed)
        yield first, first * (2 - sum(saved.values())) + late


def duration():
    path = Path(__file__).resolve().parents[1] / "build/tests/workload"
    details = subprocess.check_output([path, "--details"], text=True).splitlines()
    rows = [tuple(map(int, line.split())) for line in details if line[0].isdigit()]
    assert [i for i, _, _ in rows] == list(range(1, 466))
    print("Current course", next(line for line in details if line.startswith("foundation ")))
    print("Comparison if the threshold moved with the new median")
    groups = []
    for ms in (400, 800, 1200):
        seconds = {n: (music + keys*ms + 500)//1000 for n, music, keys in rows}
        unit = median(seconds[n] for n in range(1, 68))
        groups.append({n for n in seconds if seconds[n] >= 2*unit})
        print(ms, "ms per key, foundation", unit, "s, protected", len(groups[-1]))
    print("Common", len(set.intersection(*groups)), "union", len(set.union(*groups)))
    long_by_keys = {n for n, _, keys in rows if keys >= 120}
    print("120+ keys", len(long_by_keys), "overlap at 800 ms", len(long_by_keys & groups[1]))
    print("Also protected", len(groups[1] - long_by_keys))


if __name__ == "__main__":
    duration()
    print("First pass: 12 consecutive / at least 10 of 12 / 12 with returns")
    for keys in (4, 10, 15, 16):
        print(keys, "keys", *(f"{v:.2%}" for v in first_pass_rules(keys)))
    print("Restart all / refill at six / keep hearts until retry")
    for lesson, keys in [(409, 10), (413, 15), (465, 16)]:
        print(lesson, "expected presentations", *(round(n, 2) for n in workload(keys)))
    for case, n, p in [("Six weak slots", 6, 1/3), ("Sixteen keys", 12, .98**16)]:
        print(case, "first pass / within one retry",
              *(f"{a:.3%} / {b:.3%}" for a, b in chances(n, p)))
