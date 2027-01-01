"""Power on the actual Workbench with the two sectors saved by the silent board.

Run tests/run.py practice sections first. No synthesis or clock advance is
needed to read the list and press PLAY. With --keys also try every first key
on each resumed question and leave immediately by HOME or SELECT.
"""
from argparse import ArgumentParser
from base64 import b64encode
from contextlib import nullcontext
from hashlib import sha256
import json
from pathlib import Path
import re
from zipfile import ZipFile

from page_test import Learner, METER, PAGE, ROOT, WIDE, open_page, run_browsers

SAVES = ROOT / "build/tests/returns"
ROUTES = ("perfect", "mixed", "failed", "retried", "paused", "late")


def checkpoints(workload="workload.inc", lessons=465):
    source = (ROOT / "app/hearkey" / workload).read_text()
    threshold = 2 * int(re.search(r"FOUNDATION_SECONDS = (\d+)", source)[1])
    durations = [int(n) for n in re.findall(r"\d+", source.split("= {", 1)[1])]
    assert len(durations) == lessons + 1 and durations[0] == 0
    return {i for i, seconds in enumerate(durations) if seconds >= threshold}


def course(records=SAVES, *, workload="workload.inc", lessons=465, routes=ROUTES):
    protected = checkpoints(workload, lessons)
    # Never fill a missing part of a new board run with an old saved state.
    packed = records / "sectors.zip"
    if packed.exists() and any(records.glob("*.bin")):
        raise ValueError(f"Mixed archived and fresh sectors in {records}")
    with ZipFile(packed) if packed.exists() else nullcontext() as archive:
        for lesson in range(1, lessons + 1):
            for route in routes:
                name = f"{lesson}-{route}.bin"
                data = archive.read(name) if archive else (records / name).read_bytes()
                assert len(data) == 8192, (lesson, route)
                yield lesson, route, lesson in protected, b64encode(data).decode()


# Read the LCD targets from the SDK. The label and value together hold up to 18 cells.
BOOT = r"""async ([rows, keys, lessons = 465]) => {
    const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const core = new FM1SimulatorCore(bytes);
    const c = core.c;
    const master = Number(document.querySelector('#sim-volume').value);
    if (master !== 35) throw Error('Changed initial volume');
    const control = (kind, index, value) => core.command({type:'control', kind, index, value});
    const turn = steps => {
        control(2, 2, Math.trunc(steps / 10));
        control(2, 0, steps % 10);
    };
    const press = button => {control(0, button, 1); control(0, button, 0);};
    const display = () => core.frame().screen.targets.map(t => t.label + t.value);
    let restored = 0, strikes = 0, upper = 0;
    for (const [lesson, route, long, record] of rows) {
        const sectors = new Uint8Array(c.memory.buffer, c.sim_flash() + 13 * 4096, 8192);
        const saved = Uint8Array.from(atob(record), ch => ch.charCodeAt(0));
        const boot = () => {
            sectors.set(saved);
            c.sim_boot(0);
            control(3, 0, Math.round(master * 1023 / 100));
        };
        boot();
        let screen = display();
        const expect = (ok, message) => {
            if (!ok) throw Error(lesson + ' ' + route + ' ' + message + ' ' + JSON.stringify(screen));
        };
        const chosen = () => Number(screen[screen.indexOf('\x08') + 1]);
        const count = symbol => screen.filter(text => text === symbol).length;
        const cleanList = () => !count('\x01') && !count('\x03') && !count('\x04');
        expect(sectors.every((byte, i) => byte === saved[i]), 'boot changed saved credit');
        const completed = ['perfect', 'mixed', 'retried'].includes(route);
        const retry = route === 'late' && long;
        const paused = route === 'paused';
        // A new completion advances to the next lesson even after a jump in the list.
        const bookmark = lesson % lessons + 1;
        expect(screen.includes('Last ' + lesson), 'last lesson');
        expect(chosen() === (completed ? bookmark : lesson), 'cursor');
        if (completed) {
            turn(lesson - bookmark);
            screen = display();
            expect(chosen() === lesson, 'find the completed lesson');
            const steps = lessons === 184 ? ['SELECT \x0e1 lesson', 'KNOB 1 \x0e10 lessons']
                                          : ['SELECT \x0e1', 'KNOB 1 \x0e10 lessons'];
            expect([...steps, 'HOME Back'].every(words => screen.join(' ').includes(words)),
                   'dial steps and HOME');
            if (lessons === 184)
                expect(screen.includes('Back to ' + bookmark) && screen.includes('Start ' + lesson),
                       'wrong destination after completion');
            expect(cleanList(), 'score beside a title');
            press(8); // HOME goes back to the bookmark.
            screen = display();
            expect(chosen() === bookmark, 'lost bookmark');
            // Each new player should see the same kind of opening as on a fresh FM-1.
            const opening = () => {
                turn(lesson - chosen());
                press(12);
                screen = display();
                return screen.find(t => t.startsWith('Example ') || t === 'Q1/12');
            };
            const repeat = opening();
            c.sim_boot(1);
            control(3, 0, Math.round(master * 1023 / 100));
            screen = display();
            expect(repeat && opening() === repeat, 'different opening on a shared instrument');
            boot();
            screen = display();
        }
        const action = paused ? 'Resume' : retry ? 'Retry last 6' : 'Start';
        const gesture = paused && lessons === 184 ? 'Tap: ' : '';
        expect(screen.join(' ').includes('PLAY ' + gesture + action), action);
        expect(cleanList() && screen.includes('Paused') === paused, 'paused heading or list');
        if (lessons === 184 && (paused || retry)) {
            for (const step of [-1, 1]) {
                turn(step);
                screen = display();
                const destination = (lesson + step - 1 + lessons) % lessons + 1;
                expect(chosen() === destination && screen.includes('Start ' + destination) &&
                       screen.includes('Back to ' + lesson), 'ambiguous lesson switch');
                press(8);
                screen = display();
                expect(chosen() === lesson && screen.includes(action), 'HOME lost the current lesson');
            }
        }
        press(12);
        screen = display();
        expect(screen.includes(String(completed ? bookmark : lesson)), 'wrong lesson after PLAY');
        expect(count('\x01') === (paused ? 2 : 3) && count('\x02') === Number(paused), 'hearts');
        expect(count('\x03') === (retry ? 6 : 0), 'earned dots');
        if (paused) expect(screen.includes('Q2/13'), 'lost the missed question');
        if (paused && keys) {
            // Distinguish a shared instrument from a fresh one. A turn
            // alone does not start the lesson. PLAY, even before the first
            // question, must explain the chosen lesson on the next boot.
            c.sim_boot(1);
            control(3, 0, Math.round(master * 1023 / 100));
            turn(lesson - 1);
            screen = display();
            expect(chosen() === lesson && !screen.some(label => label.startsWith('Last ')),
                   'a turn alone created a last lesson');
            press(12);
            press(8);
            screen = display();
            expect(screen.includes('Last ' + lesson), 'unexplained lesson after HOME');
            c.sim_boot(0);
            screen = display();
            expect(chosen() === lesson && screen.includes('Last ' + lesson) &&
                   screen.includes('Start'), 'unexplained lesson on power-on');
            // A first note, including the bass of a chord, has exactly one
            // acceptable pitch class. All its octaves must work. Vary the
            // control used to leave without giving an upper tone time to expire.
            const accepted = [];
            for (let key = 0; key < 27; key++) {
                boot();
                press(12);
                screen = display();
                expect(lessons === 184 ? screen.includes('\x06') && screen.includes('Reference')
                    : screen.includes('Answer anytime') || screen.includes('Your turn'), 'no open answer');
                if (lessons === 184 && screen.includes('Skip')) {
                    expect(screen.includes('SEL') && screen.includes('PLAY') &&
                           !screen.includes('No replays') && !screen.includes('Replay'),
                           'ambiguous resume controls');
                } else expect(!screen.includes('Skip'), 'misleading replay');
                control(1, key, 1);
                control(1, key, 0);
                screen = display();
                const wrong = screen.includes('Wrong note');
                const right = screen.includes('\x07');
                expect(count('\x01') === (wrong ? 1 : 2), 'wrong initial cost at ' + key);
                const dial = (lesson + key) % 2;
                if (dial) turn(1);
                else press(8);
                screen = display();
                expect(chosen() === (lesson + dial - 1) % lessons + 1, 'lost cursor');
                const order = lessons === 184 ? "Bass first" : "Not the lowest";
                if (right) {
                    accepted.push(key);
                    expect(!screen.includes('Wrong note') && !screen.includes(order),
                           'accepted key became a miss');
                } else {
                    const reason = wrong ? 'Wrong note' : order;
                    expect(screen.includes(reason) && count('\x01') === 1 && count('\x02') === 2,
                           'missing feedback for ' + key);
                    if (!wrong) upper++;
                    if (dial) {
                        expect(screen.includes((lessons === 184 ? 'Back to ' : 'Lose place in ') + lesson),
                               'missing return lesson after a mistake');
                        press(8);
                    }
                    press(12);
                    screen = display();
                    expect(screen.includes('Q3/14') && count('\x01') === 1, 'cost changed');
                }
                strikes++;
            }
            expect(accepted.length >= 2 && accepted[0] < 12 &&
                   accepted.every((k, i) => k === accepted[0] + i * 12) &&
                   accepted.at(-1) + 12 >= 27, 'accepted keys ' + accepted);
        }
        if (retry) {
            expect(screen.includes('Q9/14'), 'lost one of the two earlier misses');
            // Read the new record too, including when the first boot used the old layout.
            c.sim_boot(0);
            control(3, 0, Math.round(master * 1023 / 100));
            screen = display();
            expect(chosen() === lesson && screen.includes('Resume'), 'retry was not saved');
            press(12);
            screen = display();
            expect(screen.includes('Q9/14') && count('\x03') === 6 && count('\x01') === 3,
                   'lost the retry after power off');
            restored++;
        }
        if (!paused && !retry)
            expect(screen.includes('Get 12 right') || screen.includes('Q1/12'), 'not a fresh start');
        expect(!screen.includes('Unsaved'), 'failed save');
    }
    return [restored, strikes, upper];
}"""


def run(browser, rows, keys, *, prefix="", verified=None, path=PAGE, lessons=465):
    context = browser.new_context(**WIDE)
    context.add_init_script(METER)
    errors = []
    context.on("weberror", lambda e: errors.append(str(e.error)))
    page = open_page(context, path)
    Learner(page).sees_chosen(1)
    restored = strikes = upper = reused = 0
    batch = 12 * len(ROUTES)
    for i in range(0, len(rows), batch):
        # BOOT starts from a fresh SDK core. The cache lives only for
        # this execution of this page on one browser.
        data = [rows[i:i + batch], keys, lessons]
        digest = sha256(json.dumps(data).encode()).digest() if verified is not None else None
        if verified is not None and digest in verified:
            restarts, played, pending = verified[digest]
            reused += len(data[0])
        else:
            restarts, played, pending = page.evaluate(BOOT, data)
            if verified is not None:
                verified[digest] = restarts, played, pending
        restored += restarts
        strikes += played
        upper += pending
    context.close()
    assert not errors, errors
    assert restored == sum(route == "late" and long for _, route, long, _ in rows)
    if verified is not None:
        print(f"{prefix}{len(rows) - reused} records executed, {reused} identical in this browser")
    print(f"{prefix}{len(rows)} records, {restored} second halves restored and rebooted")
    if keys:
        assert strikes == lessons * 27 and upper > 0
        print(f"{prefix}{strikes} first keys on return, including {upper} interrupted upper tones")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("records", type=Path, nargs="*", default=[SAVES],
                        help="Directories of simulated saves, including earlier builds")
    parser.add_argument("--keys", action="store_true", help="try all 27 keys after resuming")
    args = parser.parse_args()

    def check_returns(name, browser):
        verified = {} if len(args.records) > 1 else None
        for directory in args.records:
            run(browser, list(course(directory)), args.keys, prefix=f"{name} {directory} ",
                verified=verified)

    run_browsers(check_returns)
