"""Check the release Workbench after tests/run.py --short-course and the Web build."""
from checkpoint_page import set_sectors
from page_test import Learner, METER, ROOT, SMALL, WIDE, check_phone, open_page, run_browsers, try_controls
from return_page import course, run

PAGE = ROOT / "build/hearkey-1.html"
RECORDS = ROOT / "build/tests/short/returns"
LESSONS = 184
ROUTES = ("perfect", "failed", "retried", "paused", "late")


def opening(name, browser):
    context = browser.new_context(**WIDE)
    context.add_init_script(METER)
    errors = []
    context.on("weberror", lambda error: errors.append(str(error.error)))
    page = open_page(context, PAGE)
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.reads("Turn SELECT to browse ±1 lesson")
    learner.reads("Turn KNOB 1 to browse ±10 lessons")
    try_controls(learner)
    assert page.locator("#sim-volume").input_value() == "35"
    learner.click("PLAY")
    learner.sees("C E G")
    learner.sees("Q1/12")
    learner.sees("PLAY Skip")
    learner.hears()
    learner.sees("PLAY Replay")
    learner.sees("SEL Reference C")
    learner.reads("Turn SELECT to browse ±1 lesson")
    learner.sees("HOME Lessons")
    learner.reads("Play 1 note one blank")
    learner.reads("3 hearts left")
    text = page.locator("#display").text_content()
    assert not any(s in text for s in ("Example", "Answer anytime", "Do Mi Sol", "Play the note")), text
    lights = page.locator(".piano-key.lit")
    assert lights.count() == 3
    learner.button("SEL").hover()
    page.mouse.down()
    try:
        learner.sees("SEL lit key C")
        assert lights.count() == 1 and learner.key(7).get_attribute("aria-label") == "C4, lit"
    finally:
        page.mouse.up()
    learner.sees("PLAY Replay")
    learner.sees("SEL Reference")
    assert lights.count() == 3
    learner.type("KeyZ")
    learner.sees("Wrong note")
    learner.sees("Answer")
    learner.reads("missed")
    learner.sees("♥ ♥ ♡")
    learner.sees("Q2/13")
    learner.sees("PLAY Skip")
    learner.hears()
    learner.sees("PLAY Replay")
    learner.sees("SEL Reference")
    learner.click("HOME")
    learner.sees("PLAY Tap: Resume")
    page.wait_for_function("localStorage.getItem('hearkey.short.v1.fm1.simulator.flash.v4')")
    assert page.evaluate("localStorage.getItem('fm1.simulator.flash.v4')") is None
    page.reload()
    learner.sees("PLAY Tap: Resume")
    learner.click("PLAY")
    learner.sees("Q2/13")
    learner.sees("PLAY Skip")
    learner.hears()
    learner.sees("PLAY Replay")
    learner.sees("♥ ♥ ♡")
    learner.click("OCT ＋")
    learner.sees("OCT+1")
    learner.reads("Turn SELECT to browse ±1 lesson")
    learner.click("OCT −")
    learner.turn("SELECT")
    learner.sees_chosen(2)
    learner.sees("HOME Back to 1")
    learner.sees("PLAY Start 2")
    learner.reads("HOME Back to 1")
    learner.reads("PLAY Start 2")
    assert "Lose place" not in page.locator("#display").text_content()
    learner.click("HOME")
    learner.sees_chosen(1)
    learner.sees("PLAY Tap: Resume")
    learner.turn("KNOB 1")
    learner.sees_chosen(11)
    learner.sees("HOME Back to 1")
    learner.sees("PLAY Start 11")
    learner.click("HOME")
    learner.sees_chosen(1)
    learner.click("PLAY")
    learner.sees("Q2/13")
    learner.sees("♥ ♥ ♡")
    learner.click("HOME")
    learner.sees("PLAY Hold: Restart")
    learner.sees("PLAY Tap: Resume")
    learner.reads("PLAY Hold: Restart")
    learner.reads("PLAY Tap: Resume")
    learner.hold_play(1050)
    learner.sees("Q1/12")
    learner.sees("♥ ♥ ♥")
    assert page.locator("#sim-storage-warning").is_hidden()
    context.close()
    assert not errors, errors
    print(f"{name} first question, miss and resume: ok")


def first_play(name, browser):
    """A real press can finish before the Workbench delivers it to the audio thread."""
    with browser.new_context(**WIDE) as context:
        context.add_init_script(METER)
        context.add_init_script("""const resume = AudioContext.prototype.resume;
            AudioContext.prototype.resume = function (...args) {
                const gate = new Promise(resolve => { window.finishStartup = resolve });
                return resume.apply(this, args).then(() => gate);
            };""")
        page = open_page(context, PAGE)
        learner = Learner(page)
        learner.sees_chosen(1)
        key = "hearkey.short.v1.fm1.simulator.flash.v4"
        saved = (RECORDS / "1-paused.bin").read_bytes()
        for action in ("tap", "hold", "Space", "cancel"):
            set_sectors(page, key, saved)
            learner.sees("PLAY Tap: Resume")
            if action == "tap":
                learner.turn("SELECT")
                learner.sees_chosen(2)
                learner.turn("SELECT", "−")
                learner.sees_chosen(1)
                learner.click("PLAY")
            elif action == "Space":
                page.keyboard.press("Space", delay=1000)
            else:
                learner.button("PLAY").click(delay=1000)
            assert page.locator("#sim-start").is_disabled()
            if action == "cancel":
                learner.click("HOME")
            page.evaluate("finishStartup()")
            page.wait_for_function("window.workbenchTime?.() > 1.3")
            if action == "cancel":
                learner.sees("PLAY Tap: Resume", 2)
                learner.click("PLAY")
            if action in ("tap", "cancel"):
                learner.sees("Q2/13", 2)
                learner.sees("♥ ♥ ♡")
            else:
                learner.sees("Q1/12", 2)
                learner.sees("♥ ♥ ♥")
                learner.sees("PLAY Replay")
                learner.click("HOME")
                learner.sees("PLAY Tap: Resume")
                page.reload()
                learner.sees("PLAY Tap: Resume", 3)
                learner.click("PLAY")
                page.evaluate("finishStartup()")
                learner.sees("Q1/12", 3)
            assert learner.button("PLAY").get_attribute("aria-pressed") == "false"
            print(name, "first PLAY", action, "ok", flush=True)


def check(name, browser):
    rows = list(course(RECORDS, workload="short_workload.inc", lessons=LESSONS, routes=ROUTES))
    run(browser, rows, True, prefix=f"{name} ", path=PAGE, lessons=LESSONS)
    opening(name, browser)
    first_play(name, browser)
    with browser.new_context(**SMALL) as context:
        context.add_init_script(METER)
        check_phone(context, open_page(context, PAGE), short=True)
    print(name, "phone rotation and touch: ok", flush=True)


if __name__ == "__main__":
    run_browsers(check, pages=(PAGE,))
