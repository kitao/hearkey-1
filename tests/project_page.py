"""Compare training audio with empty and occupied FM-1 flash, entirely in memory."""
from pathlib import Path
import sys

from checkpoint_page import PRACTICE, RECORD, TRIAL, load_position, visible_warning
from page_test import Learner, METER, PAGE, WIDE, run_browsers


COMPARE = """async () => {
    const code = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const master = Number(document.querySelector('#sim-volume').value);
    if (master !== 35) throw Error('unexpected master');
    const sector = 4096;
    const crc = (...parts) => {
        let n = -1;
        for (const part of parts) for (const byte of part) {
            n ^= byte;
            for (let bit = 0; bit < 8; bit++) n = (n >>> 1) ^ ((n & 1) ? 0xedb88320 : 0);
        }
        return ~n;
    };

    function populate(c, flash, kind) {
        // app/project.c stores the MIDI settings at the end of slot 16.
        if (kind === 'local off' || kind === 'staged' || kind === 'live out') {
            const start = sector * (kind === 'staged' ? 16 : 15);
            const header = new Uint32Array(flash.buffer, flash.byteOffset + start, 5);
            header.set([0x36534d46, 1, 15, 0, 0]);
            const settings = flash.subarray(start + sector - 12, start + sector);
            const flags = kind === 'live out' ? 32 | 6 : 8;
            settings.set([0, 0, 0, 0, 0x10, 0x32, 0x54, 0x96, 0, 0, flags, 0]);
            header[3] = crc(flash.subarray(start, start + 12), settings);
        }
        if (kind === 'tracks off' || kind === 'shared channel') {
            const start = flash.length - sector;
            const session = start + 8 + 16 * 200;
            const data = new DataView(flash.buffer, flash.byteOffset);
            data.setUint32(start, 0x54314d46, true);
            data.setUint32(start + 4, 2, true);
            data.setUint32(session, 0x31534d46, true);
            flash.fill(kind === 'tracks off' ? 2 : 0, session + 4, session + 12);
            flash.fill(0, session + 12, session + 20);
            data.setUint32(session + 20, crc(flash.subarray(session, session + 20)), true);
        }
        if (kind === 'project') {
            if (c.sim_factory_project(0)) throw Error('factory project');
            const header = new Uint32Array(flash.buffer, flash.byteOffset, 5);
            header.set([0x36504d46, 1, 0, 0, 0]);
            flash.set(new Uint8Array(c.memory.buffer, c.sim_file(), 4064), 20);
            const settings = flash.subarray(sector - 12, sector);
            settings.fill(0);
            header[3] = crc(flash.subarray(0, 12), settings, flash.subarray(20, sector - 12));
        }
    }

    function play(kind) {
        const core = new FM1SimulatorCore(code);
        const c = core.c;
        const flash = new Uint8Array(c.memory.buffer, c.sim_flash(), 536576);
        populate(c, flash, kind);
        const before = flash.slice();
        c.sim_boot(0);
        c.hearkey_seed(30);
        c.sim_midi_ports(6, 0);
        c.sim_midi_capture(1);
        const control = (kind, index, value) => core.command({type:'control', kind, index, value});
        control(3, 0, Math.round(master * 1023 / 100));
        control(0, 12, 1);
        control(0, 12, 0);
        if (kind === 'external input') {
            const file = new Uint8Array(c.memory.buffer, c.sim_file(), 32);
            file.set([0x90, 60, 99]);
            if (c.sim_midi(3)) throw Error('MIDI input');
        }
        if (kind === 'project save') {
            const packet = [0x7d, 70, 77, 2, 7, 1, 0, 13, 0];
            const sum = packet.reduce((n,x) => n + x, 0);
            const file = new Uint8Array(c.memory.buffer, c.sim_file(), 32);
            file.set([0xf0, ...packet, (-sum) & 127, 0xf7]);
            if (c.sim_midi(packet.length + 3)) throw Error('project request');
        }
        const frames = c.sim_block_frames();
        // Use the board's first opening. Add the comparison note after the model.
        const audio = new Float32Array(2 * Math.ceil(19 * 44100 / frames) * frames);
        let pos = 0;
        function until(ms) {
            while (pos < ms * 44.1) {
                const addr = c.sim_render();
                audio.set(new Float32Array(c.memory.buffer, addr, 2 * frames), 2 * pos);
                pos += frames;
            }
        }
        until(17800);
        control(0, 3, 1);
        until(18000);
        control(0, 3, 0);
        until(18150);
        control(1, 7, 1);
        until(18300);
        control(1, 7, 0);
        if (!core.frame().screen.targets.some(t => (t.label + t.value).includes('Correct')))
            throw Error(kind + ' failed the first graded key');
        until(19000);
        if (flash.some((v,i) => (i < 13 * sector || i >= 15 * sector) && before[i] !== v))
            throw Error(kind + ' changed non-training flash');
        let rejected = false;
        while (c.sim_midi_output()) {
            const reply = new Uint8Array(c.memory.buffer, c.sim_file(), 12);
            if ((reply[0] & 0xf0) === 0x90) throw Error('question note sent over MIDI');
            if (reply[0] === 0xf0 && reply[5] === 71 && (reply[8] & 64)) rejected = true;
        }
        if (kind === 'project save' && !rejected) throw Error('no refusal of project save');
        return {audio, progress: flash.slice(13 * sector, 15 * sector)};
    }
    const baseline = play('empty');
    if (!baseline.audio.some(v => Math.abs(v) > 0.01)) throw Error('silent baseline');
    const result = {};
    for (const kind of ['local off', 'staged', 'live out', 'tracks off', 'shared channel', 'project',
                        'external input', 'project save']) {
        const {audio, progress} = play(kind);
        if (progress.some((v,i) => v !== baseline.progress[i])) throw Error(kind + ' changed progress');
        result[kind] = [audio.findIndex((v, i) => v !== baseline.audio[i]),
                        audio.reduce((max, v) => Math.max(max, Math.abs(v)), 0)];
    }
    return result;
}"""


def damaged_saves(page, record):
    learner = Learner(page)
    load_position(page, 465, "sixth", record)
    learner.sees("PLAY Resume")
    page.evaluate("key => { sessionStorage.intact = localStorage.getItem(key); }", record)
    for damage in ("truncated", "invalid"):
        page.evaluate("""([key, damage]) => {
            const image = sessionStorage.intact;
            if (atob(image).length !== 536576) throw Error('bad fixture');
            sessionStorage.damaged = damage === 'truncated' ? image.slice(0, -4) : '!' + image.slice(1);
            localStorage.setItem(key, sessionStorage.damaged);
        }""", [record, damage])
        page.reload()
        learner.sees("PLAY Start")
        visible_warning(page)
        learner.click("PLAY")
        learner.sees("Example " if record == RECORD else "Get 12 right")
        visible_warning(page)
        assert page.evaluate("key => localStorage.getItem(key) === sessionStorage.damaged", record)
    page.evaluate("key => localStorage.setItem(key, sessionStorage.intact)", record)
    page.reload()
    learner.sees_chosen(465)
    learner.sees("PLAY Resume")
    page.locator("#sim-storage-warning").wait_for(state="hidden")


def check(name, browser):
    context = browser.new_context(**WIDE)
    context.add_init_script(METER)
    page = context.new_page()
    page.goto(path.as_uri())
    page.locator("#display").filter(has_text="▶").wait_for(state="attached")
    if path.name == PAGE.name:
        cases = page.evaluate(COMPARE)
        print(name, "first different sample and peak", cases, flush=True)
        assert all(index == -1 for index, _ in cases.values()), "Saved setup changed training audio"
    damaged_saves(page, PRACTICE if path.name == TRIAL.name else RECORD)
    context.close()
    print(name, path.name, "damaged saves preserved", flush=True)


if __name__ == "__main__":
    path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else PAGE
    run_browsers(check, sys.argv[2:] or ("chromium", "webkit"), pages=(path,))
