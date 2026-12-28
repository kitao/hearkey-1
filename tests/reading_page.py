"""Compare the literal LCD with the Workbench's accessible status on the same saved turns."""
import re
import sys

from checkpoint_page import RECORD, set_sectors
from page_test import Learner, WIDE, run, run_browsers
from reload_page import positions


def check_reading(learner, records):
    page = learner.page
    learner.sees_chosen(1)
    learner.reads("selected 1")
    assert page.locator("#reading").get_attribute("lang") == "en"
    assert page.locator("#display").is_hidden()
    assert page.locator("#sim-volume").input_value() == "35"

    def begin(lesson, question=1):
        data, _, hearings, keys = records[lesson, question, 0]
        set_sectors(page, RECORD, data)
        learner.sees_chosen(lesson)
        learner.click("PLAY")
        learner.sees("Your turn" if hearings == 1 else "Answer anytime")
        return keys

    def strike(key):
        learner.key(key).click(delay=28)

    # The first symbol is already lit when the contact arrives. Only its color changes.
    first, second = begin(11, 3)
    learner.sees("♪ _")
    learner.reads("2 blanks")
    strike(first)
    learner.reads("1 accepted one blank")
    learner.sees("♪ ♪")
    learner.reads("1 accepted one blank")
    strike(second)
    learner.sees("Correct")

    begin(191)
    learner.sees("_ – _")
    learner.reads("one blank then listen only to one chord then one blank")

    for number, groups in ((222, 1), (242, 2), (311, 3)):
        keys = begin(number)
        assert len(keys) == 4 * groups
        empty = "3 blanks then one blank"
        complete = "3 accepted then 1 accepted"
        if number == 222:
            learner.reads(f"listen only to one chord then {empty} then listen only to 2 chords")
        learner.reads(" then ".join([empty] * groups))
        for i, key in enumerate(keys):
            strike(key)
            if i % 4 == 2:
                learner.reads("3 accepted then one blank")
        learner.sees("Correct")
        learner.reads(" then ".join([complete] * groups))

    def spoken(text):
        return " ".join(re.findall(r"[A-G]|flat|sharp", text.replace("♭", "flat").replace("#", "sharp")))

    # A simultaneous group is one visual word, with each name read separately.
    for number in (222, 242, 311):
        keys = begin(number)
        strike(next(k for k in range(12) if all((k - v) % 12 for v in keys[:3])))
        learner.reads("missed ")
        lines = page.locator("#display").text_content().splitlines()
        index = next(i for i, line in enumerate(lines) if line in ("Hear an excerpt", "Hear the answer"))
        groups = []
        for line in lines[index + 1:]:
            if not re.fullmatch(r"[A-G♭# ]+", line):
                break
            groups.extend(line.split())
        assert len(groups) == len(keys) // 2, groups
        assert [len(re.findall("[A-G]", g)) for g in groups] == [3, 1] * (len(keys) // 4), groups
        learner.reads("missed " + " then ".join(map(spoken, groups)))

    # A wide gap after three names on the first row, then a new row.
    # The middle passage in 420 starts with the same note that ended the first.
    for number in (409, 420, 427):
        keys = begin(number)
        for key in keys[:4]:
            strike(key)
        if number == 409:
            learner.reads("4 accepted 3 blanks then listen only to 3 chords then "
                          "3 blanks then listen only to 2 chords")
        strike(keys[4] + 1)
        learner.sees("Wrong note")
        learner.reads("missed ")
        lines = page.locator("#display").text_content().splitlines()
        start = lines.index("Hear an excerpt") + 1
        first, second = (line.split() for line in lines[start:start + 2])
        assert len(first) + len(second) == len(keys)
        first, second = list(map(spoken, first)), list(map(spoken, second))
        learner.reads(" ".join(first[:3] + ["then", first[3], "missed"] + first[4:]
                               + ["then"] + second))
        learner.sees("Q2/13")
        learner.reads("Q2/13")
        for selector in ("#display", "#reading"):
            text = page.locator(selector).text_content()
            for previous in ("Wrong note", "Hear an excerpt", "Adds 1 question", "missed "):
                assert previous not in text, (number, selector, previous)

    melody = begin(465)
    for part, keys in enumerate((melody, records[465, 1, 1][-1]), 1):
        learner.sees(f"{part}/2")
        learner.reads(f"part {part} of 2")
        for key in keys:
            strike(key)
        learner.sees("Part 1 of 2 right" if part == 1 else "Correct")
    learner.reads("1 of 12 right")


if __name__ == "__main__":
    wanted = {(n, 1, 0) for n in (191, 222, 242, 311, 409, 420, 427, 465)}
    records = positions(wanted | {(11, 3, 0), (465, 1, 1)})

    def check(name, browser):
        run(browser, lambda context, page: check_reading(Learner(page), records), **WIDE)
        print(f"Workbench reading in {name}: ok", flush=True)

    run_browsers(check, sys.argv[1:] or ("chromium", "webkit"))
