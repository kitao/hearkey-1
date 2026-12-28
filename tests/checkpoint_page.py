"""Use the two Workbench builds in the same clean browser origin, never the owner's profile.
Run tests/run.py sections and tests/run.py --checkpoint first for both sets of positions.
Use --scanner after tests/run.py --scanner sections to exercise the instrument records.
"""
from argparse import ArgumentParser
from base64 import b64encode
from pathlib import Path
import re

from page_test import Learner, METER, PAGE, ROOT, WIDE, run_browsers

TRIAL = PAGE.with_name("hearkey-1-checkpoint.html")
LESSONS = (409, 413, 465)
RECORD = "fm1.simulator.flash.v4"
PRACTICE = "hearkey.checkpoint." + RECORD
REGULAR_SAVES = ROOT / "build/tests"


def set_sectors(page, record, sectors):
    # Transfer the test board's two sectors into a clean Workbench flash image.
    assert len(sectors) == 8192
    page.evaluate("""async ([storage, payload]) => {
      const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
      const core = new FM1SimulatorCore(bytes);
      const c = core.c;
      const flash = new Uint8Array(c.memory.buffer, c.sim_flash(), 536576);
      flash.set(Uint8Array.from(atob(payload), c => c.charCodeAt(0)), 13 * 4096);
      let text = '';
      for (let i = 0; i < flash.length; i += 16384)
        text += String.fromCharCode(...flash.subarray(i, i + 16384));
      localStorage.setItem(storage, btoa(text));
    }""", [record, b64encode(sectors).decode()])
    page.reload()


def load_position(page, lesson, stage, record=PRACTICE):
    directory = ROOT / "build/tests/checkpoint" if record == PRACTICE else REGULAR_SAVES
    data = (directory / f"{lesson}-{stage}.bin").read_bytes()
    assert len(data) == 8192 + (stage in ("sixth", "mixed", "upper"))
    set_sectors(page, record, data[:8192])
    learner = Learner(page)
    if stage in ("finished", "perfect"):
        learner.sees(f"Last {lesson}")
        learner.sees_chosen(LESSONS[(LESSONS.index(lesson) + 1) % len(LESSONS)])
    else:
        learner.sees_chosen(lesson)
    return data[8192:]


def occupied_sectors(page, data):
    learner = Learner(page)
    set_sectors(page, RECORD, data)
    learner.sees_chosen(1)
    learner.click("PLAY")
    learner.sees("Unsaved")
    learner.sees("Answer anytime")
    learner.click("HOME")
    learner.sees("Unsaved")
    learner.sees("Lost on power-off")
    learner.sees("Keep playing")
    learner.sees("PLAY Resume")
    learner.turn("SELECT")
    learner.sees("Lose place in 1")
    learner.sees("Unsaved")
    page.reload()
    learner.sees_chosen(1)
    learner.sees("PLAY Start")
    assert "Unsaved" not in page.locator("#display").text_content()
    assert page.evaluate("""key => btoa(atob(localStorage.getItem(key)).slice(13 * 4096, 15 * 4096))""",
                         RECORD) == b64encode(data).decode()


def visible_warning(page):
    page.wait_for_function("""() => {
      const warning = document.querySelector('#sim-storage-warning');
      const rect = warning.getBoundingClientRect();
      const lcd = document.querySelector('#sim-screen').getBoundingClientRect();
      return !warning.hidden && warning.textContent.includes('Unsaved changes') &&
        rect.height && rect.left >= 0 && rect.right <= innerWidth &&
        rect.top >= 0 && rect.bottom <= innerHeight &&
        (rect.bottom <= lcd.top || rect.top >= lcd.bottom);
    }""", timeout=3000)


def browser_storage(page, record):
    learner = Learner(page)
    warning = page.locator("#sim-storage-warning")
    # Simulate quota exhaustion on the sixth complete answer of a one-hearing song.
    key, = load_position(page, 465, "sixth", record)
    learner.click("PLAY")
    learner.sees("Your turn")
    page.evaluate("""storage => {
      const write = Storage.prototype.setItem;
      window.permitWrite = () => { Storage.prototype.setItem = write; };
      Storage.prototype.setItem = function(key, value) {
        if (key === storage) throw new DOMException('No space', 'QuotaExceededError');
        return write.call(this, key, value);
      };
    }""", record)
    before = learner.key(key).bounding_box()
    learner.key(key).click(delay=50)
    learner.sees("First 6 complete")
    visible_warning(page)
    assert "saved" not in page.locator("#display").text_content()
    assert learner.key(key).bounding_box() == before
    learner.click("HOME")
    learner.sees("PLAY Resume")
    visible_warning(page)
    for width, height in ((375, 667), (667, 375), (1100, 820)):
        page.set_viewport_size({"width": width, "height": height})
        page.locator("#sim-screen").evaluate("e => e.scrollIntoView({block: 'start'})")
        visible_warning(page)
    if record == RECORD:
        # The first five successes and the partial answer survived, the sixth did not.
        page.reload()
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Your turn")
        learner.sees("Q8/14")
        learner.sees("● ● ● ● ● ○")
        learner.key(key).click(delay=50)
        learner.sees("First 6 complete")
    else:
        # The next hearing saves the in-memory checkpoint after access returns.
        page.evaluate("window.permitWrite()")
        learner.click("PLAY")
        learner.sees("Answer anytime")
    warning.wait_for(state="hidden")
    page.reload()
    learner.sees("PLAY Resume")
    learner.click("PLAY")
    learner.sees("● ● ● ● ● ● ○")

    # Refuse only the initial read. A later write must not overwrite the previous session.
    page.add_init_script("""{
      const read = Storage.prototype.getItem;
      Storage.prototype.getItem = function(key) {
        if (key === sessionStorage.refuseRead) {
          delete sessionStorage.refuseRead;
          throw new DOMException('No access', 'SecurityError');
        }
        return read.call(this, key);
      };
    }""")
    # The first display update and the storage error can arrive in either order.
    # WebKit sometimes reported an undelivered resize notification on this path.
    for _ in range(12):
        page.evaluate("key => { sessionStorage.refuseRead = key; }", record)
        page.reload()
        learner.sees("PLAY Start")
        visible_warning(page)
    learner.click("PLAY")
    learner.sees("Example ")
    visible_warning(page)
    page.reload()
    learner.sees_chosen(465)
    learner.sees("PLAY Resume")
    assert warning.is_hidden()


def restart_from_first(learner):
    learner.click("HOME")
    learner.sees("PLAY Resume")
    learner.sees("Hold PLAY Restart")
    learner.hold_play(1050)
    learner.sees(re.compile(r"Get 12 right|Q1/12"))
    learner.sees("♥ ♥ ♥")


def retry(page, lesson):
    learner = Learner(page)
    load_position(page, lesson, "early")
    learner.sees("PLAY Start")
    learner.click("PLAY")
    learner.sees(re.compile(r"Get 12 right|Q1/12"))
    learner.sees("♥ ♥ ♥")

    # Only the mixed run can distinguish a refill at six from keeping the same hearts.
    for stage, hearts, question, failed in (("sixth", "♥ ♥ ♥", "Q7/12", "retry"),
                                            ("mixed", "♥ ♡ ♡", "Q9/14", "repeat")):
        key, = load_position(page, lesson, stage)
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Your turn" if lesson == 465 else "Answer anytime")
        learner.sees(hearts)
        learner.key(key).click(delay=60)
        learner.sees("First 6 complete")
        learner.sees("♥ ♥ ♥")
        page.reload()
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("● ● ● ● ● ● ○")
        learner.sees(question)
        learner.sees("♥ ♥ ♥")
        restart_from_first(learner)

        load_position(page, lesson, failed)
        learner.sees("PLAY Retry last 6")
        learner.turn("SELECT")
        learner.sees(f"Lose place in {lesson}")
        learner.click("HOME")
        learner.sees("PLAY Retry last 6")
        learner.click("PLAY")
        learner.sees(question)
        learner.sees("● ● ● ● ● ● ○")
        learner.sees("♥ ♥ ♥")
        learner.hears()
        learner.type("Escape")
        learner.sees("PLAY Resume")
        page.reload()
        learner.sees_chosen(lesson)
        learner.sees("PLAY Resume")
        learner.type("Space")
        learner.sees(question)
        learner.sees("♥ ♥ ♥")

    for stage in ("perfect", "finished"):
        load_position(page, lesson, stage)
        learner.sees("PLAY Start")
        display = page.locator("#display").text_content()
        assert not any(char in display for char in "♥●○"), display


def regular(page):
    learner = Learner(page)
    for number in LESSONS:
        key, = load_position(page, number, "sixth", RECORD)
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Your turn" if number == 465 else "Answer anytime")
        learner.sees("♥ ♡ ♡")
        learner.key(key).click(delay=55)
        learner.sees("First 6 complete")
        page.reload()
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Q9/14")
        learner.sees("♥ ♡ ♡")
        learner.sees("Answer anytime")
        # At most one distinct pitch class can start either line.
        for key in (0, 1, 2):
            learner.key(key).click(delay=60)
            if "Wrong" in page.locator("#display").text_content():
                break
        learner.sees("Hear an excerpt")
        page.reload()
        learner.sees("PLAY Retry last 6")
        learner.click("PLAY")
        learner.sees("Q9/14")
        learner.sees("● ● ● ● ● ● ○")
        learner.sees("♥ ♥ ♥")
        restart_from_first(learner)
    for action in ("HOME", "SELECT"):
        key, = load_position(page, 97, "upper", RECORD)
        learner.click("PLAY")
        learner.sees("Answer anytime")
        learner.key(key).click(delay=40)
        if action == "HOME":
            learner.type("Escape")
            learner.sees("PLAY Resume")
        else:
            learner.turn("SELECT")
            learner.sees("Lose place in 97")
        learner.sees("Not the lowest", 1)
        learner.sees("♥ ♥ ♡", 1)
        page.reload()
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Q2/13")
        learner.sees("♥ ♥ ♡")
    key, = load_position(page, 97, "upper", RECORD)
    learner.click("PLAY")
    learner.sees("Answer anytime")
    learner.key(key).click(delay=50)
    page.reload()
    learner.sees("PLAY Resume")
    learner.click("PLAY")
    learner.sees("Q2/13")
    learner.sees("♥ ♥ ♡")


def compare(browser):
    context = browser.new_context(**WIDE)
    context.add_init_script(METER)
    errors = []
    context.on("weberror", lambda e: errors.append(str(e.error)))
    files = {path.name: path for path in (PAGE, TRIAL)}
    # The browser fulfills both requests locally, so the file URLs do not have to share storage.
    origin = "https://workbench.invalid/"
    context.route("**/*", lambda route: route.fulfill(path=files[Path(route.request.url).name])
                  if Path(route.request.url).name in files else route.abort())
    page = context.new_page()
    page.goto(origin + PAGE.name)
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.turn("SELECT")
    learner.click("PLAY")
    learner.sees("Example 1")
    page.wait_for_function("key => localStorage.getItem(key)", arg=RECORD)
    page.goto(origin + TRIAL.name)
    learner.sees_chosen(409)
    learner.sees("3 hearts per half")
    learner.sees("SELECT ±1 lesson")
    assert learner.knob("KNOB 1").evaluate("knob => knob.inert")
    normal = page.evaluate("key => localStorage.getItem(key)", RECORD)
    for number in (413, 465, 409):
        learner.turn("SELECT")
        learner.sees_chosen(number)
        learner.sees("SELECT ±1 lesson")
        if number != 409:
            learner.sees("HOME Back")
        else:
            assert "HOME Back" not in page.locator("#display").text_content()
    for lesson in LESSONS:
        retry(page, lesson)
        assert normal == page.evaluate("key => localStorage.getItem(key)", RECORD)
        assert page.locator("#sim-storage-warning").is_hidden()
    page.goto(origin + PAGE.name)
    learner.sees_chosen(2)
    assert normal == page.evaluate("key => localStorage.getItem(key)", RECORD)
    regular(page)
    occupied_sectors(page, b"Z" * 8192)
    # Even one apparently empty slot cannot identify the following data.
    occupied_sectors(page, (b"\xff" * 256 + b"Z" * (4096 - 256)) * 2)
    browser_storage(page, RECORD)
    page.goto(origin + TRIAL.name)
    browser_storage(page, PRACTICE)
    assert not errors, errors
    context.close()


def startup(browser):
    # Wait for the next gesture before resolving the real audio request.
    # The machine's startup speed must not decide which path this test takes.
    with browser.new_context(**WIDE) as context:
        context.route("**/*", lambda r: r.fulfill(path=PAGE) if r.request.url.endswith(PAGE.name)
                      else r.abort())
        context.add_init_script(METER)
        context.add_init_script("""const resume = AudioContext.prototype.resume;
            AudioContext.prototype.resume = function (...args) {
                const gate = new Promise(resolve => { window.finishStartup = resolve });
                return resume.apply(this, args).then(() => gate);
            };""")
        page = context.new_page()
        page.goto("https://workbench.invalid/" + PAGE.name)
        learner = Learner(page)
        learner.sees_chosen(1)
        for action, selection in (("Escape", 409), ("HOME", 409), ("SELECT", 410), ("KNOB 1", 419)):
            load_position(page, 409, "sixth", RECORD)
            learner.sees("PLAY Resume")
            saved = page.evaluate("key => localStorage.getItem(key)", RECORD)
            page.keyboard.press("Space")
            assert page.locator("#sim-start").is_disabled()
            if action == "Escape":
                page.keyboard.press(action)
            elif action == "HOME":
                learner.click(action)
            else:
                learner.turn(action)
            page.evaluate("finishStartup()")
            page.wait_for_function("!document.querySelector('#sim-start').disabled")
            page.wait_for_function("window.workbenchTime?.() > 0.3")
            learner.sees_chosen(selection, seconds=2)
            assert page.evaluate("key => localStorage.getItem(key)", RECORD) == saved
            page.reload()
            learner.sees_chosen(409)
            learner.sees("PLAY Resume")


def check_pages(name, browser):
    startup(browser)
    compare(browser)
    print(f"regular and trial checkpoints, interrupted chord and separate progress in {name}: ok",
          flush=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--scanner", action="store_true", help="Use the contact decoder's regular saves")
    if parser.parse_args().scanner:
        REGULAR_SAVES = REGULAR_SAVES / "scanner"
    print("Regular positions from", REGULAR_SAVES, flush=True)
    run_browsers(check_pages, pages=(PAGE, TRIAL))
