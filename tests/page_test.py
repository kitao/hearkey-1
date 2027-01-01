"""Practice in the finished page with real browsers, their sound and their storage.

Needs Playwright with Chromium and WebKit, and build/hearkey-1-legacy.html from tools/build_web.py --legacy.
The sound is measured inside the page and does not reach the loudspeakers.
"""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import sys

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "build/hearkey-1-legacy.html"
WIDE = {"viewport": {"width": 1100, "height": 820}}
SMALL = {"viewport": {"width": 700, "height": 600}, "has_touch": True}

# The scripts of the Workbench, and the parts of its page that somebody sees and touches.
SCRIPTS = "I18n.js", "WebUpdate.js", "Simulator.js", "Samples.js"
PANEL = re.compile(r'<div id="sim-device".*?<div id="sim-keyboard"[^>]*></div>', re.DOTALL)
STYLES = re.compile(r"<style>.*?</style>", re.DOTALL)

# The page connects the firmware to a meter instead of the loudspeakers.
METER = """
const connect = AudioNode.prototype.connect;
AudioNode.prototype.connect = function (target, ...rest) {
  if (target !== this.context.destination) return connect.call(this, target, ...rest);
  const meter = new AnalyserNode(this.context, {fftSize: 8192});
  connect.call(this, meter);
  window.workbenchTime = () => meter.context.currentTime;
  window.loudness = () => {
    const samples = new Float32Array(meter.fftSize);
    meter.getFloatTimeDomainData(samples);
    return Math.max(...samples.map(Math.abs));
  };
  return target;
};
"""


def check_workbench(path=PAGE):
    """The page is the Workbench of the manufacturer, with files as the manufacturer has
    published them, and not something that looks like it."""
    page = path.read_text(encoding="utf-8")
    checksums = json.loads((ROOT / "sdk/manifest.json").read_text(encoding="utf-8"))["files"]
    for name in ("Update.html.in", *SCRIPTS):
        content = (ROOT / "sdk" / name).read_bytes()
        assert hashlib.sha256(content).hexdigest() == checksums[f"sdk/{name}"], f"{name} changed"
        text = content.decode()
        parts = [PANEL.search(text)[0], *STYLES.findall(text)] if name not in SCRIPTS else [text]
        assert all(part in page for part in parts), f"the page does not contain {name}"


class Learner:
    """Someone in front of the page."""

    def __init__(self, page):
        self.page = page

    def sees(self, text, seconds=20):
        display = self.page.locator("#display")
        display.filter(has_text=text).wait_for(state="attached", timeout=1000 * seconds)

    def sees_chosen(self, lesson, seconds=20):
        self.sees(f"▶ {lesson} ", seconds)

    def reads(self, words, seconds=3):
        reading = self.page.locator("#reading")
        reading.filter(has_text=words).wait_for(state="attached", timeout=1000 * seconds)
        tree = " ".join(reading.aria_snapshot().split())
        assert "status" in tree and words in tree, (words, tree)
        assert not any(mark in tree for mark in "♥♡●○·_–▶♪"), tree

    def hears(self, seconds=2):
        self.page.wait_for_function("window.loudness?.() > 0.01", timeout=1000 * seconds)

    def hears_nothing(self, seconds=2):
        self.page.wait_for_function("window.loudness?.() < 0.001", timeout=1000 * seconds)

    def button(self, name):
        return self.page.locator(".panel-button", has_text=re.compile(f"^{re.escape(name)}"))

    def key(self, index):
        return self.page.locator(f'.piano-key[data-key="{index}"]')

    def knob(self, name):
        return self.page.locator(".encoder", has_text=name)

    def dial(self, name):
        return self.knob(name).locator(".dial")

    def turn(self, name, sign="＋"):
        self.knob(name).hover()
        self.knob(name).get_by_text(sign).click()

    def click(self, name):
        self.button(name).click(delay=60)

    def skip(self):
        """Not at once, because PLAY takes a second press for a slip."""
        self.page.wait_for_timeout(700)
        self.type("Space")

    def type(self, key):
        self.page.keyboard.press(key, delay=60)

    def hold_play(self, milliseconds, *, keyboard=False):
        """Simulator.c ticks the firmware from rendered samples. A busy
        browser can take much longer than one real second to render one."""
        page = self.page
        if keyboard:
            page.keyboard.down("Space")
        else:
            self.button("PLAY").hover()
            page.mouse.down()
        try:
            start, wall = page.evaluate("[workbenchTime(), performance.now()]")
            page.wait_for_function("end => workbenchTime() >= end",
                                   arg=start + milliseconds / 1000, timeout=10000)
            elapsed, real = page.evaluate("([start, wall]) => [1000 * (workbenchTime() - start), "
                                          "performance.now() - wall]", [start, wall])
        finally:
            if keyboard:
                page.keyboard.up("Space")
            else:
                page.mouse.up()
        print(page.context.browser.browser_type.name, "held PLAY, ms",
              round(elapsed), "audio,", round(real), "wall", flush=True)


def is_lit(control):
    return "lit" in control.get_attribute("class").split()


def practice(learner):
    page = learner.page
    learner.turn("SELECT")
    learner.sees_chosen(2)
    learner.click("PLAY")
    learner.sees("Example 1 of 2")
    learner.reads("PLAY unavailable Skip")
    learner.reads("PLAY Skip")
    learner.hears()
    assert is_lit(learner.button("PLAY")), "PLAY is dark"
    learner.skip()
    learner.sees("Example 2 of 2")
    learner.skip()
    learner.sees("Hear the bass note")
    learner.skip()
    learner.sees("Answer anytime")
    learner.sees("Q1/12")
    learner.sees("Play the bass note")
    learner.sees("Same instrument")
    learner.sees("Compare with Do")
    assert page.locator(".piano-key.lit").count() == 1, "the tonic has no lamp"
    assert learner.key(7).get_attribute("aria-label") == "C4, lit"

    # Lesson 2 never asks for F, the lowest key of the panel.
    learner.type("KeyZ")
    learner.sees("Wrong note")
    learner.sees("Adds 1 question")
    learner.sees("♥ ♥ ♡")
    learner.reads("2 hearts left")
    learner.hears()
    learner.sees("Compare with Do")

    page.reload()
    learner.sees("PLAY Resume")
    learner.type("Space")
    learner.sees("Hear the bass note")
    learner.sees("♥ ♥ ♡")
    learner.sees("Q2/13")
    learner.type("Escape")
    learner.sees_chosen(2)
    page.wait_for_timeout(200)
    learner.hold_play(1300, keyboard=True)
    learner.sees("Example 1")
    learner.sees("♥ ♥ ♥")
    learner.sees("Get 12 right")


def drag(page, dial, pixels):
    box = dial.bounding_box()
    x, y = box["x"] + box["width"] / 2, box["y"] + box["height"] / 2
    page.mouse.move(x, y)
    page.mouse.down()
    page.mouse.move(x, y - pixels, steps=10)
    page.mouse.up()


def try_mouse(learner):
    """Keys, knobs and the wheel."""
    page = learner.page
    learner.click("HOME")
    key = learner.key(7)
    key.hover()
    page.mouse.down()
    assert "held" in key.get_attribute("class"), "the key does not go down"
    learner.hears()
    page.mouse.up()
    assert "held" not in key.get_attribute("class"), "the key does not come up"
    learner.hears_nothing(5)
    learner.turn("KNOB 1")
    learner.sees_chosen(11)
    learner.sees("SELECT ±1 HOME Back")
    learner.sees("KNOB 1 ±10 lessons")
    learner.dial("SELECT").hover()
    page.mouse.wheel(0, 100)
    learner.sees_chosen(10)
    for _ in range(8):  # Two fingers on a trackpad.
        page.mouse.wheel(0, -10)
    learner.sees_chosen(12)
    drag(page, learner.dial("SELECT"), 12)
    learner.sees_chosen(14)
    learner.click("HOME")
    learner.sees_chosen(1)


def try_controls(learner):
    """What HearKey-1 does not use cannot be pressed. The display shows every pixel once."""
    page = learner.page
    for name in ("PRESETS", "ALGORITHM", "KNOB 2", "KNOB 3", "KNOB 4"):
        assert learner.knob(name).evaluate("knob => knob.inert"), f"{name} can be turned"
    pressable = page.locator(".panel-button:not([inert])").all_text_contents()
    assert pressable == ["OCT −", "OCT ＋", "SEL", "HOME", "PLAYSTOP"], f"{pressable} react"
    box = page.locator("#sim-screen").bounding_box()
    assert box["width"] == box["height"] == 240, f"the display has the size {box}"
    for hidden in ("#sim-volume", "#mode-library", "#sim-factory", "#sim-status", "#sim-tracks", ".lcd-target"):
        assert not page.locator(hidden).first.is_visible(), f"{hidden} edits sounds"
    assert learner.key(0).get_attribute("aria-label") == "F3"
    learner.button("OCT ＋").press("Enter")
    page.wait_for_function("document.querySelector('[data-button=\"1\"]').matches('.lit')")
    assert learner.key(0).get_attribute("aria-label") == "F4"
    assert learner.key(26).get_attribute("aria-label") == "G6"
    learner.button("OCT −").press("Enter")
    page.wait_for_function("!document.querySelector('[data-button=\"1\"]').matches('.lit')")


def try_assistive_click(learner):
    """Software that reads the page aloud clicks without a pointer."""
    learner.button("PLAY").evaluate("button => button.click()")
    learner.sees("Listen first")
    learner.type("Escape")
    learner.sees_chosen(1)


def check_course(learner):
    """Read the actual LCD texts from the embedded Workbench firmware at clock zero."""
    learner.sees_chosen(1)
    course = (ROOT / "curriculum/course.md").read_text(encoding="utf-8")
    lessons = re.findall(r"^\| (\d+) \| ([^|]+) \| ([^|]+) \| [^|]+ \| ([^|]+) \|", course, re.MULTILINE)
    sets = {"1 3 5": " Do Mi Sol", "1–5": " Do Re Mi Fa Sol", "1–7": " All 7 notes"}
    titles = []
    for number, title, task, material in lessons:
        notes = ""
        if task in ("M1", "B1"):
            notes = next((label for degrees, label in sets.items()
                          if material.startswith(degrees + " ")), "")
        titles.append([number, title, notes])
    assert len(titles) == 465
    learner.page.evaluate("""async titles => {
      const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
      const turn = core => core.command({type: 'control', kind: 2, index: 0, value: 1});
      const press = (core, index) => {
        for (const value of [1, 0]) core.command({type: 'control', kind: 0, index, value});
      };

      // A new browser and the same first gesture must not produce an identical deck.
      for (const lesson of [1, 2]) {
        const records = new Set();
        for (let i = 0; i < 6; i++) {
          const core = new FM1SimulatorCore(bytes);
          if (lesson === 2) turn(core);
          press(core, 12);
          const c = core.c;
          const flash = new Uint8Array(c.memory.buffer, c.sim_flash() + 13 * 4096, 512);
          records.add(flash.slice(16).join(','));
        }
        if (records.size !== 6) throw Error('Same initial records in lesson ' + lesson);
      }

      const panel = new FM1SimulatorCore(bytes);
      const title = inList => {
        const labels = panel.frame().screen.targets;
        const top = inList ? labels.find(t => t.label === '\\x08').rect[1] : 12;
        return labels.filter(t => t.rect[0] >= 24 && t.rect[0] < 216 &&
                                  t.rect[1] >= top && t.rect[1] < top + 32)
                     .map(t => t.label + t.value).join(' ');
      };
      for (const [number, name, notes] of titles) {
        const expected = number + ' ' + name;
        if (title(true) !== expected) throw Error('List: ' + expected + ' / ' + title(true));
        press(panel, 12); // PLAY
        if (title(false) !== expected + notes)
          throw Error('Lesson: ' + expected + notes + ' / ' + title(false));
        press(panel, 8);  // HOME
        turn(panel);
      }
      if (title(true) !== titles[0].slice(0, 2).join(' ')) throw Error('SELECT does not wrap');
    }""", titles)


def try_everything(context, page):
    learner = Learner(page)
    check_course(learner)
    try_mouse(learner)
    try_controls(learner)
    try_assistive_click(learner)
    practice(learner)


def lcd_visible(page):
    # The scroller can cut off the LCD even when its box fits in the window.
    return page.locator("#sim-screen").evaluate("""lcd => new Promise(resolve => {
      const observer = new IntersectionObserver(([entry]) => {
        observer.disconnect();
        const {width, height} = entry.intersectionRect;
        resolve(width === 240 && height === 240);
      });
      observer.observe(lcd);
    })""")


def check_edges(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.click("PLAY")
    for _ in range(3):
        learner.skip()
    for i, (width, height) in enumerate(((375, 667), (667, 375))):
        learner.sees(f"Q{i + 1}/{12 + i}")
        learner.sees("Answer anytime")
        page.set_viewport_size({"width": width, "height": height})
        page.wait_for_function("() => !document.querySelector('#panel-scroll').hidden")
        assert lcd_visible(page)
        page.evaluate("""right => {
          const panel = document.querySelector('.device-scroll');
          const lcd = document.querySelector('#sim-screen').getBoundingClientRect();
          panel.scrollLeft += Math.round(right ? lcd.right - innerWidth + 2 : lcd.left - 2);
        }""", i == 0)
        box = page.locator("#sim-screen").bounding_box()
        assert box["x"] >= 0 and box["x"] + box["width"] <= width
        assert not lcd_visible(page)
        learner.type("KeyN")  # D, outside the opening triad.
        learner.sees("Wrong note")
        assert lcd_visible(page)


def check_phone(context, page, *, short=False):
    learner = Learner(page)
    learner.sees_chosen(1)

    def portrait():
        page.set_viewport_size({"width": 375, "height": 667})
        sees_lcd()
        page.wait_for_function("""() => {
          const hint = document.querySelector('#panel-scroll');
          const box = hint.getBoundingClientRect();
          return hint.textContent.includes('right for PLAY') &&
            box.top >= 0 && box.bottom <= innerHeight;
        }""", timeout=3000)

    def sees_lcd():
        page.wait_for_function("""() => {
          const box = document.querySelector('#sim-screen').getBoundingClientRect();
          return box.width === 240 && box.height === 240 && box.left >= 0 &&
            box.right <= innerWidth && box.top >= 0 && box.bottom <= innerHeight;
        }""", timeout=3000)
        assert page.locator("#panel-scroll").is_visible()
        assert lcd_visible(page)

    portrait()
    learner.button("PLAY").tap()
    learner.sees("Q1/12" if short else "Listen first")
    sees_lcd()
    page.set_viewport_size({"width": 667, "height": 375})
    sees_lcd()
    page.wait_for_function("""() => {
      const box = document.querySelector('[data-button="12"]').getBoundingClientRect();
      return box.right <= innerWidth && box.bottom <= innerHeight;
    }""", timeout=3000)
    portrait()
    learner.sees("C E G" if short else "Hear the melody")
    for i, key in enumerate((1, 25)):
        learner.sees(f"Q{i+1}/{12+i}")
        learner.sees("Play 1 note" if short else "Answer anytime")
        hold = i == 1
        if hold:
            page.set_viewport_size({"width": 667, "height": 375})
            sees_lcd()
        target = learner.key(key)
        target.scroll_into_view_if_needed()
        if context.browser.browser_type.name == "chromium":
            touch = context.new_cdp_session(page)
            rect = target.bounding_box()
            point = {"x": rect["x"] + rect["width"]/2, "y": rect["y"] + rect["height"]/2}
            start = page.locator("#sim-screen").bounding_box()
            touch.send("Input.dispatchTouchEvent", {"type": "touchStart", "touchPoints": [point]})
            learner.sees("Wrong note")
            if hold:
                learner.sees("Q3/14")
            assert page.locator("#sim-screen").bounding_box() == start
            touch.send("Input.dispatchTouchEvent", {"type": "touchEnd", "touchPoints": []})
            touch.detach()
        else:
            target.tap()
        learner.sees("Q3/14" if hold and context.browser.browser_type.name == "chromium"
                     else "Wrong note")
        sees_lcd()
        learner.sees(("♥ ♥ ♡", "♥ ♡ ♡")[i])


def two_fingers(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    page.set_viewport_size({"width": 375, "height": 667})
    touch = context.new_cdp_session(page)

    def contacts(kind, *points):
        touch.send("Input.dispatchTouchEvent", {"type": kind, "touchPoints": [
            {"id": i + 1, "x": x, "y": y} for i, (x, y) in enumerate(points)
        ]})

    for knob, step in (("SELECT", 1), ("KNOB 1", 10)):
        dial = learner.dial(knob)
        dial.scroll_into_view_if_needed()
        box = dial.bounding_box()
        x = box["x"] + box["width"] / 2
        y = box["y"] + box["height"] / 2 - 16
        other = x, y + 36
        contacts("touchStart", (x, y))
        contacts("touchStart", (x, y), other)
        contacts("touchMove", (x, y - 1), other)
        page.wait_for_timeout(120)
        learner.sees_chosen(1, 1)
        contacts("touchMove", (x, y - 7), other)
        contacts("touchEnd")
        learner.sees_chosen(1 + step, 1)
        learner.type("Escape")
        learner.sees_chosen(1, 1)
    touch.detach()


def begin_with_touch(context, page):
    """In a small window the panel keeps its size and can be moved."""
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.button("PLAY").tap()
    learner.sees("Listen first")
    learner.hears()


def begin_with_wheel(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.dial("SELECT").hover()
    page.mouse.wheel(0, -100)
    learner.sees_chosen(2)
    learner.click("PLAY")
    learner.sees("2 Low Notes #1")
    learner.hears()


def try_computer_keys(learner):
    page = learner.page
    codes = ("KeyZ KeyS KeyX KeyD KeyC KeyF KeyV KeyB KeyH KeyN KeyJ KeyM Comma KeyL "
             "Period Semicolon Slash Quote KeyQ Digit2 KeyW Digit3 KeyE KeyR Digit5 KeyT Digit6")
    shortcuts = "ZSXDCFVBHNJM,L.;/'Q2W3ER5T6"
    notes = "F F# G G# A A# B C C# D D# E".split()
    assert page.locator("#computer-keys kbd").all_text_contents() == list(shortcuts)
    for i, code in enumerate(codes.split()):
        key = learner.key(i)
        assert key.get_attribute("aria-keyshortcuts") == shortcuts[i]
        assert key.evaluate("""(key, note) => {
            const pair = document.querySelector('#computer-keys').children[key.dataset.key];
            const center = el => el.getBoundingClientRect().left + el.getBoundingClientRect().width / 2;
            return Math.abs(center(key) - center(pair)) < 1 &&
                   pair.classList.contains('black') === key.classList.contains('black') &&
                   pair.lastElementChild.textContent === note && key.ariaLabel === note;
        }""", notes[i % 12] + str((53 + i) // 12 - 1)), code
        page.keyboard.down(code)
        assert "held" in key.get_attribute("class"), code
        page.keyboard.up(code)
        assert "held" not in key.get_attribute("class"), code
    pitches = page.locator("#computer-keys > span > span")
    for button, first, last in [("＋", "F4", "G6"), ("−", "F3", "G5"),
                                ("−", "F2", "G4"), ("＋", "F3", "G5")]:
        learner.click("OCT " + button)
        pitches.first.filter(has_text=first).wait_for()
        assert pitches.last.text_content() == last


def begin_with_keyboard(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    try_computer_keys(learner)
    learner.dial("SELECT").focus()
    page.keyboard.press("Escape")
    page.keyboard.press("Space")
    learner.sees("Listen first")
    learner.hears()
    learner.sees("Answer anytime")
    learner.button("SEL").focus()
    page.keyboard.press("Escape")
    learner.sees("PLAY Resume")
    page.keyboard.press("Space")
    learner.sees("Q1/12")


def leave_example(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    for _ in range(4):
        learner.turn("SELECT")
    learner.sees_chosen(5)
    assert "Last " not in page.locator("#display").text_content()
    learner.click("PLAY")
    learner.sees("Example ")
    learner.type("Escape")
    learner.sees("Last 5")
    page.reload()
    learner.sees_chosen(5)
    learner.sees("Last 5")
    learner.sees("PLAY Start")
    learner.click("PLAY")
    learner.sees("Example ")


def return_to_tab(context, page):
    learner = Learner(page)
    learner.sees_chosen(1)
    learner.click("PLAY")
    learner.sees("Example 1")
    page.evaluate("window.samePage = true; window.dispatchEvent(new Event('blur'))")
    learner.sees("Answer anytime")
    page.evaluate("window.dispatchEvent(new Event('focus'))")
    page.wait_for_timeout(300)
    assert page.evaluate("window.samePage === true")
    learner.sees("Answer anytime", 1)


def repeat_reference(context, page):
    learner = Learner(page)
    for lesson in (1, 2):
        learner.sees_chosen(lesson)
        learner.click("PLAY")
        learner.sees("Answer anytime")
        learner.sees("Same instrument")
        learner.hears_nothing(10)
        learner.button("SEL").hover()
        page.mouse.down()
        learner.hears()
        page.mouse.up()
        learner.hears_nothing(5)
        learner.sees("Q1/12")
        learner.sees("♥ ♥ ♥")
        learner.type("Escape")
        learner.sees("PLAY Resume")
        learner.click("PLAY")
        learner.sees("Answer anytime", 1)
        learner.sees("Compare with Do", 1)
        learner.sees("lit key Do = C", 1)
        learner.sees("PLAY Hear again", 1)
        assert is_lit(learner.key(7)), "missing reference during the opening chords on resume"
        learner.key(9).click(delay=60)  # Re is outside the first two lessons.
        learner.sees("Wrong note", 1)
        learner.sees("♥ ♥ ♡")
        learner.click("HOME")
        learner.sees("PLAY Resume", 1)
        learner.sees("Wrong note", 1)
        learner.sees("♥ ♥ ♡", 1)
        if lesson == 1:
            learner.turn("SELECT")
            learner.sees("Lose place in 1")
            wait_for_clear_list(page)
    # Stop on the third miss, then hand the instrument to another player.
    for cost in ("♥ ♡ ♡", "♡ ♡ ♡"):
        learner.click("PLAY")
        learner.sees("Answer anytime")
        learner.key(9).click(delay=60)
        learner.sees(cost, 1)
        learner.click("HOME")
        learner.sees_chosen(2)
    wait_for_clear_list(page)
    for knob, number in (("SELECT", 3), ("KNOB 1", 12)):
        learner.turn(knob)
        learner.sees_chosen(number)
        learner.sees("3 hearts")
        assert "Wrong note" not in page.locator("#display").text_content()
        learner.click("HOME")
        learner.sees_chosen(2)
        learner.sees("PLAY Start")
        assert "Wrong note" not in page.locator("#display").text_content()
    for start, lesson in ((2, 7), (7, 10)):
        for _ in range(lesson - start):
            learner.turn("SELECT")
        learner.sees_chosen(lesson)
        learner.click("PLAY")
        learner.sees("Example ")
        learner.sees("Notes + direction")
        learner.click("HOME")


def wait_for_clear_list(page):
    page.wait_for_function("""() => {
      const text = document.querySelector('#display').textContent;
      return !text.includes('Wrong note') && !text.includes('♡');
    }""", timeout=3000)


def use_two_tabs(context, page):
    """The first tab goes on from what the second one has saved, at the latest when the learner
    comes back to it. Here every tab believes that it always has the focus."""
    learner = Learner(page)
    learner.click("PLAY")
    learner.sees("Listen first")
    page.evaluate("window.dispatchEvent(new Event('blur'))")
    page.evaluate("window.memory = JSON.stringify(localStorage)")
    other = Learner(open_page(context))
    other.turn("SELECT")
    other.click("PLAY")
    other.sees("Example ")
    other.skip()
    other.sees("Example 2 of 2")
    other.skip()
    other.sees("Answer anytime")
    page.wait_for_function("window.memory !== JSON.stringify(localStorage)")
    page.evaluate("window.dispatchEvent(new Event('focus'))")
    learner.sees_chosen(2)


def open_page(context, path=PAGE):
    page = context.new_page()
    page.goto(path.as_uri())
    return page


def run(browser, scene, **options):
    errors = []
    context = browser.new_context(**options)
    context.on("weberror", lambda error: errors.append(str(error.error)))
    context.add_init_script(METER)
    page = open_page(context)
    scene(context, page)
    for warning in ("#sound-problem", "#sim-storage-warning"):
        assert page.locator(warning).is_hidden(), page.locator(warning).text_content()
    assert not errors, errors
    context.close()


def run_browsers(check, names=("chromium", "webkit"), pages=(PAGE,), *, alongside=()):
    """Each independent route has its own driver. Keep steps inside a session in order."""
    def verify(job):
        name, route = job
        with sync_playwright() as playwright:
            with getattr(playwright, name).launch() as browser:
                route(name, browser)

    files = {path: hashlib.sha256(path.read_bytes()).hexdigest() for path in pages}
    for path, digest in files.items():
        check_workbench(path)
        print(f"{path.name} {digest} manufacturer Workbench: ok", flush=True)
    jobs = [(name, route) for route in (check, *alongside) for name in names]
    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(verify, jobs))
    for path, digest in files.items():
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, f"{path} changed"


def check_page(name, browser):
    for scene in (try_everything, leave_example, begin_with_wheel, begin_with_keyboard,
                  return_to_tab, use_two_tabs):
        run(browser, scene, **WIDE)
    if name == "chromium":
        run(browser, two_fingers, **SMALL)
    run(browser, begin_with_touch, **SMALL)
    print(f"controls and tabs in {name}: ok", flush=True)


def check_reference_and_phone(name, browser):
    run(browser, repeat_reference, **WIDE)
    run(browser, check_phone, **SMALL)
    run(browser, check_edges, **SMALL)
    print(f"reference and phone in {name}: ok", flush=True)


if __name__ == "__main__":
    run_browsers(check_page, sys.argv[1:] or ("chromium", "webkit"),
                 alongside=(check_reference_and_phone,))
