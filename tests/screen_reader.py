"""Read live Workbench announcements with a local copy of Guidepup's virtual reader.

This supplementary test does not install a package, enable system speech or alter
the page on disk. It cannot measure what a person hears over the instrument.
"""
from argparse import ArgumentParser
from base64 import b64encode
from hashlib import sha256
from pathlib import Path

from page_test import Learner, WIDE, run, run_browsers


# @guidepup/virtual-screen-reader 0.36.0, lib/esm/index.browser.js
READER = "b4061c65555449bf9fefbda7775b19abe4304b6243eaf1cc290707f4ad185bf1"
START = """async url => {
    const {virtual} = await import(url);
    window.reader = virtual;
    await virtual.start({container: document.body});
}"""


def check(context, page, source):
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.reads("selected 1")
    assert page.locator("#sim-volume").input_value() == "35"
    context.set_offline(True)
    context.route("https://**/*", lambda route: route.abort())
    context.route("http://**/*", lambda route: route.abort())
    page.evaluate(START, source)
    cursor = 0

    def announced(*words):
        nonlocal cursor
        lines = page.evaluate("() => reader.spokenPhraseLog()")
        for index in range(cursor, len(lines)):
            message = " ".join(lines[index].split())
            if all(word in message for word in words):
                cursor = index + 1
                return message
        raise AssertionError((words, lines[cursor:]))

    learner.turn("SELECT")
    learner.sees_chosen(2)
    announced("selected 2", "Low Notes #1", "PLAY Start")
    learner.click("PLAY")
    learner.reads("PLAY Skip")
    announced("Example 1 of 2", "Hear the bass note", "3 hearts left", "PLAY Skip")
    learner.skip()
    learner.sees("Example 2 of 2")
    announced("Example 2 of 2")
    learner.skip()
    learner.sees("Hear the bass note")
    learner.skip()
    learner.sees("Answer anytime")
    learner.reads("Play the bass note")
    announced("Q1/12", "Play the bass note", "Same instrument", "Compare with Do", "Answer anytime")
    learner.type("KeyZ")
    learner.sees("Wrong note")
    learner.reads("2 hearts left")
    announced("Wrong note", "2 hearts left", "Adds 1 question")
    learner.reads("Q2/13", seconds=12)
    prompt = announced("Q2/13", "2 hearts left")
    assert not any(word in prompt for word in ("Wrong note", "Adds 1 question", "missed")), prompt
    learner.type("Escape")
    learner.sees_chosen(2)
    learner.reads("PLAY Resume")
    announced("selected 2", "PLAY Resume")

    # Rewriting the hidden engine label must not announce it during a lesson.
    lines = page.evaluate("() => reader.spokenPhraseLog()")
    page.evaluate("() => reader.stop()")
    for selector in ("#device-sync-status", "#sim-engine-state"):
        status = page.locator(selector)
        assert status.is_hidden() and not status.aria_snapshot()
    sound = page.locator("#sim-audio-state")
    assert sound.is_visible() and "status" in sound.aria_snapshot()
    assert not any("Panel ready" in line for line in lines)
    tree = page.locator("body").aria_snapshot()
    assert "Panel ready" not in tree and "selected 2" in tree
    print(context.browser.browser_type.name, "ordered announcements passed, no hidden readiness message")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("module", type=Path)
    parser.add_argument("browsers", nargs="*", default=["chromium", "webkit"])
    args = parser.parse_args()
    module = args.module.read_bytes()
    if sha256(module).hexdigest() != READER:
        parser.error("Check the local Guidepup version and file.")
    url = "data:text/javascript;base64," + b64encode(module).decode()
    for browser in args.browsers:
        run_browsers(lambda _, b: run(b, lambda c, p: check(c, p, url), **WIDE),
                     (browser,))
