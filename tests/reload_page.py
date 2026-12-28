"""Reload the Workbench on the first confirmation or with a piano key still down.

Use the matching direct and scanner power records. Unlike power_page.py, this
checks the browser's own save and restore path through the live audio thread.
"""
from base64 import b64decode
import re
import sys

from playwright.sync_api import TimeoutError as PlaywrightTimeout

from checkpoint_page import RECORD, set_sectors
from page_test import Learner, WIDE, run, run_browsers
from power_page import batches


# A 50 ms key press doesn't say when a reload actually started. Measure from
# keydown, before the Workbench sends the event to the audio thread. Keep only
# the timings in session storage, never the program's progress.
WATCH = """([record, label, strikes]) => {
    sessionStorage.removeItem('timings');
    const display = document.getElementById('display');
    const keys = [], audio = [], writes = [];
    const save = Storage.prototype.setItem;
    Storage.prototype.setItem = function (key, value) {
        const result = save.call(this, key, value);
        if (key === record) writes.push(performance.now());
        return result;
    };
    function restart() {
        const start = keys.at(-1);
        const timings = {
            gap: start - keys[0],
            audioGap: (audio.at(-1) - audio[0]) * 1000,
            priorWrites: writes.filter(t => t < start).map(t => t - start),
            writes: writes.filter(t => t >= start).map(t => t - start),
            reload: performance.now() - start,
        };
        sessionStorage.setItem('timings', JSON.stringify(timings));
        location.reload();
    }
    window.addEventListener('keydown', () => {
        keys.push(performance.now());
        // AudioContext time observed on the page, not the firmware contact clock.
        audio.push(window.workbenchTime());
        if (keys.length !== strikes) return;
        if (!label) {
            setTimeout(restart, 40);
            return;
        }
        const observer = new MutationObserver(() => {
            if (!display.textContent.includes(label)) return;
            observer.disconnect();
            restart();
        });
        observer.observe(display, {childList: true, subtree: true, characterData: true});
    }, true);
}"""


def reload_on_key(learner, keys, label=None):
    page = learner.page
    shortcuts = [learner.key(key).get_attribute("aria-keyshortcuts").lower() for key in keys]
    page.evaluate(WATCH, [RECORD, label, len(keys)])
    for shortcut in shortcuts[:-1]:
        page.keyboard.press(shortcut, delay=16)
    with page.expect_event("domcontentloaded", timeout=4000):
        page.keyboard.down(shortcuts[-1])
    page.keyboard.up(shortcuts[-1])
    return page.evaluate("JSON.parse(sessionStorage.getItem('timings'))")


def positions(wanted):
    records = {}
    for batch in batches():
        for lesson, question, _, part, octave, hearings, keys, _, data in batch:
            index = lesson, question, part
            if index in wanted:
                records[index] = b64decode(data)[:8192], octave, hearings, keys
    assert records.keys() == wanted
    return records


def check(browser, records):
    def scene(context, page):
        learner = Learner(page)
        learner.sees_chosen(1)
        assert page.locator("#sim-volume").input_value() == "35"

        def play(lesson, question=1, part=0):
            sectors, octave, hearings, keys = records[lesson, question, part]
            set_sectors(page, RECORD, sectors)
            learner.sees_chosen(lesson)
            learner.click("PLAY")
            learner.sees("Your turn" if hearings == 1 else "Answer anytime")
            if octave:
                learner.click("OCT " + ("＋" if octave > 0 else "−"))
                learner.sees(f"OCT{octave:+d}")
            return keys

        def resume(lesson, keys, prompt, hearts, dots, notes, label=None):
            times = reload_on_key(learner, keys, label)
            # Observe the restored answer even when a write missed the deadline.
            # A provisional miss and a lost second write have the same wall timing.
            try:
                learner.sees_chosen(lesson)
                learner.sees("PLAY Resume")
                learner.click("PLAY")
                learner.sees(prompt, 3)
                text = page.locator("#display").text_content()
                assert [text.count(c) for c in "♥●♪"] == [hearts, dots, notes]
                assert times and times["writes"]
                if not label:
                    assert times["reload"] <= 55
                if len(keys) == 2:
                    assert 0 < times["gap"] <= 120
            except (AssertionError, PlaywrightTimeout) as error:
                text = page.locator("#display").text_content()
                actual = re.findall(r"Q\d+/\d+", text), [text.count(c) for c in "♥●♪"]
                raise AssertionError((lesson, prompt, [hearts, dots, notes], actual, times)) from error
            print(context.browser.browser_type.name, lesson, prompt, label or "held", times, flush=True)

        # The third question has a prior miss. Neither the charge nor the
        # provisional cost of the upper note should be applied twice.
        for question, prior in ((1, 0), (3, 1)):
            bass, upper, _ = play(97, question)
            resume(97, [upper], f"Q{question+1}/{13+prior}", 2-prior, prior, 0)
            play(97, question)
            resume(97, [upper, bass], f"Q{question}/{12+prior}", 3-prior, prior, 2)

        # The first two-call question has one earlier miss in both opening
        # lessons. Reload at the first confirmation, before hearing call two.
        for lesson in (1, 2):
            keys = play(lesson, 5)
            learner.sees("1/2")
            resume(lesson, keys, "2/2", 2, 3, 0, "Part 1 of 2 right")
            learner.sees("Q5/13")
            learner.sees("Answer anytime")
            learner.sees("Compare with Do")
            learner.reads("part 2 of 2")
            learner.key(records[lesson, 5, 1][-1][0]).click(delay=60)
            learner.sees("Correct")
            learner.sees("Q6/13")

        for lesson, question, part, label, prompt, dots in (
            (128, 1, 0, "Part 1 of 2 right", "2/2", 0),
            (175, 1, 0, "Part 1 of 2 right", "2/2", 0),
            (71, 1, 0, "Correct", "Q2/12", 1),
            (465, 6, 1, "First 6 complete", "Q7/12", 6),
        ):
            keys = play(lesson, question, part)
            for key in keys[:-1]:
                learner.key(key).click(delay=18)
            resume(lesson, keys[-1:], prompt, 3, dots, 0, label)
            if lesson == 128:
                learner.sees("Listen first 2/2")
                learner.sees("Compare with ")
                learner.reads("part 2 of 2")
                learner.sees("Answer anytime 2/2")

        keys = play(430)
        learner.key(keys[0]).click(delay=18)
        learner.sees("♪")
        resume(430, keys[1:2], "Q1/12", 3, 0, 2)
        learner.sees("Your turn")
        learner.sees("No more hearings")
        learner.hears_nothing()

    run(browser, scene, **WIDE)


if __name__ == "__main__":
    records = positions({(1, 5, 0), (1, 5, 1), (2, 5, 0), (2, 5, 1),
                         (97, 1, 0), (97, 3, 0), (71, 1, 0),
                         (128, 1, 0), (175, 1, 0), (465, 6, 1), (430, 1, 0)})
    run_browsers(lambda name, browser: check(browser, records), sys.argv[1:] or ("chromium", "webkit"))
