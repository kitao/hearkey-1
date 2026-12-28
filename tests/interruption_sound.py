"""Measure the charged note and both buzzer pulses on the Workbench.

Run tests/run.py practice sections first. Timing and scoring have separate silent tests.
"""
from base64 import b64encode
from hashlib import sha256
import json

from playwright.sync_api import sync_playwright
from page_test import METER, PAGE, ROOT, WIDE, check_workbench


MEASURE = """async ([record, key, action, immediate, again]) => {
    const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const core = new FM1SimulatorCore(bytes);
    const c = core.c;
    const control = (kind, index, value) => core.command({type:'control', kind, index, value});
    const press = button => {control(0, button, 1); control(0, button, 0);};
    const sectors = new Uint8Array(c.memory.buffer, c.sim_flash() + 13 * 4096, 8192);
    sectors.set(Uint8Array.from(atob(record), ch => ch.charCodeAt(0)));
    c.sim_boot(0);
    const master = Number(document.querySelector('#sim-volume').value);
    control(3, 0, Math.round(master * 1023 / 100));
    press(12);
    const frames = c.sim_block_frames();
    // For a same-block interruption let the performance die away completely,
    // so its tail cannot be mistaken for the learner's note.
    const wait = immediate ? 14 : 0.8;
    for (let i = 0; i < wait * 44100; i += frames) c.sim_render();
    control(1, key, 1);
    if (!immediate)
        for (let i = 0; i < 0.05 * 44100; i += frames) c.sim_render();
    if (action === 'SELECT') control(2, 0, 1);
    else press(action === 'HOME' ? 8 : 12);
    control(1, key, 0);
    const levels = [];
    let energy = 0, count = 0;
    let started = false;
    while (levels.length < (again ? 110 : 75)) {
        if (again && !started && levels.length >= 12) {
            press(12);
            started = true;
        }
        const address = c.sim_render();
        const samples = new Float32Array(c.memory.buffer, address, 2 * frames);
        for (const sample of samples) {
            energy += sample * sample;
            if (++count === 882) {
                levels.push(Math.round(100 * Math.log10(energy / count + 1e-12)) / 10);
                energy = count = 0;
            }
        }
    }
    return {master, levels};
}"""


def main():
    check_workbench()
    digest = sha256(PAGE.read_bytes()).hexdigest()
    out = ROOT / "build/listening" / digest
    out.mkdir(parents=True, exist_ok=True)
    data = (ROOT / "build/tests/97-upper.bin").read_bytes()
    assert len(data) == 8193
    upper = b64encode(data[:-1]).decode()
    opening = b64encode((ROOT / "build/tests/returns/1-paused.bin").read_bytes()).decode()
    with sync_playwright() as playwright:
        with playwright.chromium.launch() as browser:
            context = browser.new_context(**WIDE)
            context.add_init_script(METER)
            page = context.new_page()
            page.goto(PAGE.as_uri())
            page.locator("#display").filter(has_text="▶ 1 ").wait_for(state="attached")
            for name, record, key, immediate in (("97", upper, data[-1], False),
                                                  ("97-fast", upper, data[-1], True),
                                                  ("1-fast", opening, 9, True)):
                for action in ("HOME", "SELECT", "PLAY"):
                    result = page.evaluate(MEASURE, [record, key, action, immediate])
                    (out / f"{name}-{action}.json").write_text(json.dumps(result))
                    assert result["master"] == 35
                    levels = result["levels"]
                    note = max(levels[:18])
                    first, gap, second = max(levels[37:47]), min(levels[48:52]), max(levels[54:64])
                    print(name, action, "note, pulse, gap, pulse in dBFS", note, first, gap, second)
                    assert min(first, second) > max(-60, gap + 10)
                    if immediate:
                        assert note > max(-60, min(levels[26:33]) + 10)
                    if action == "PLAY":
                        continue
                    # Start again 120 ms into the feedback. The next opening
                    # must leave both original pulses and the gap intact.
                    resume = page.evaluate(MEASURE, [record, key, action, immediate, True])
                    (out / f"{name}-{action}-play.json").write_text(json.dumps(resume))
                    assert resume["master"] == 35
                    audio = resume["levels"]
                    assert audio[34:68] == levels[34:68], (name, action, "buzzer changed")
                    assert max(audio[80:]) > -60, (name, action, "no opening after PLAY")
    assert sha256(PAGE.read_bytes()).hexdigest() == digest


if __name__ == "__main__":
    main()
