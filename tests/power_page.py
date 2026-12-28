"""On the Workbench, power off before every stroke in each part of a lesson.

Run tests/run.py power and tests/run.py --scanner power first. The test board
supplies the two initial sectors per part. All later keys use the Workbench's
own saves. The music clock stays at zero and no samples are requested.
"""
from argparse import ArgumentParser
from base64 import b64encode
from collections import defaultdict
import gzip
from hashlib import sha256
import json
from pathlib import Path
import re

from page_test import Learner, METER, PAGE, ROOT, WIDE, open_page, run_browsers
from return_page import checkpoints


RECORDS = ROOT / "build/tests"


def course_formats():
    # M4+H2/3 is one two-part task. Only a slash followed by a letter
    # separates alternatives. A slash followed by a number gives chord size.
    course = (ROOT / "curriculum/course.md").read_text(encoding="utf-8")
    rows = re.findall(r"^\| (\d+) \| [^|]+ \| ([^|]+) \| [^|]+ \| ([^|]+) \|", course, re.M)
    assert [int(n) for n, _, _ in rows] == list(range(1, 466))
    reviews = {int(n) for n, _, material in rows if re.search(r", \d+ of each$", material)}
    return {int(n): set(re.split(r"/(?=[MBHWK])", text)) for n, text, _ in rows}, reviews


def check_prompts(rows, prompts, expected, reviews, seen):
    assert len(rows) == len(prompts)
    for row, prompt in zip(rows, prompts):
        lesson, question, parts, part = row[:4]
        if not part:
            task = []
        task.append(prompt)
        if part + 1 == parts:
            # Opening comparisons and paired review questions ask twice for
            # one skill. In a duet the second part asks for a different skill.
            if parts == 2 and task[0] == task[1]:
                assert lesson <= 6 or lesson in reviews, (lesson, question, task)
                actual = task[0]
            else:
                actual = "+".join(task)
            assert actual in expected[lesson], (lesson, question, actual, expected[lesson])
            seen[lesson].add(actual)


def power_records(folder):
    """Stream old simulated sectors without unpacking the archive to disk."""
    path = folder / "power.bin"
    if path.exists():
        return path.open("rb")
    return gzip.open(folder / "power.bin.gz", "rb")


def batches(folder=RECORDS):
    protected = checkpoints()
    batch = []
    with power_records(folder) as direct, power_records(folder / "scanner") as scanned:
        for lesson in range(1, 466):
            for number in range(1, 14):
                parts = 1
                index = 0
                while index < parts:
                    header = scanned.readline()
                    assert header == direct.readline(), (lesson, number, index)
                    n, q, total, part, octave, hearings, keys = json.loads(header)
                    assert (n, q, part) == (lesson, number, index)
                    if not index:
                        parts = total
                    assert 1 <= parts <= 2 and total == parts
                    assert octave in (-1, 0, 1) and hearings in (0, 1, 2)
                    assert keys and all(0 <= key < 27 for key in keys)
                    sectors = scanned.read(16384)
                    assert len(sectors) == 16384 and sectors == direct.read(16384), (n, q, part)
                    batch.append([n, q, parts, part, octave, hearings, keys, n in protected,
                                  b64encode(sectors).decode()])
                    index += 1
            if len(batch) >= 64:
                yield batch
                batch = []
        assert not scanned.read(1) and not direct.read(1)
    if batch:
        yield batch


PLAY = r"""async rows => {
    const bytes = await FM1Web.assetBytes(FM1_SIMULATOR, 2097152, 'bad firmware');
    const core = new FM1SimulatorCore(bytes);
    const c = core.c;
    const master = Number(document.querySelector('#sim-volume').value);
    if (master !== 35) throw Error('Changed initial volume');
    const control = (kind, index, value) => core.command({type:'control', kind, index, value});
    const tap = (index, kind=0) => {control(kind,index,1); control(kind,index,0);};
    // Read the task from the LCD before any notes have been entered.
    // A row of twelve blanks could mean four triads or three seventh chords.
    const prompts = [];
    function format(labels, targets) {
        const blanks = targets.filter(t => t.label + t.value === '\x06');
        const n = blanks.length;
        if (!n || blanks.some(({rect:[x,y,w,h]},i) => y !== blanks[0].rect[1] ||
            x < 0 || y < 0 || w <= 0 || h <= 0 || x+w > 240 || y+h > 240 ||
            (i && x < blanks[i-1].rect[0] + blanks[i-1].rect[2])))
            throw Error('Misplaced answer blanks');
        const words = labels.filter(t => t.startsWith('Play '));
        if (words.length !== 1) throw Error('Expected one task on the LCD');
        const task = words[0];
        if (task === (n === 1 ? 'Play the note' : 'Play the melody')) return 'M'+n;
        if (task === (n === 1 ? 'Play the bass note' : 'Play the bass')) return 'B'+n;
        if (task === 'Play the home note' && n === 1) return 'K1';
        const groups = [];
        let end = -1;
        for (const {rect:[x,,width]} of blanks) {
            if (x !== end) groups.push(0);
            groups[groups.length-1]++;
            end = x + width;
        }
        const moving = task === 'Play each chord';
        const chords = moving ? groups.length / 2 : groups.length;
        const hint = moving ? 'Then its 2nd bass' : 'Lowest note first';
        if (!labels.includes(hint) || !Number.isInteger(chords) ||
            (!moving && task !== (chords === 1 ? 'Play the chord' : 'Play the chords')) ||
            !groups.every((size,i) => size === (moving && i%2 ? 1 : groups[0])))
            throw Error('Inconsistent chord display: '+task+' '+groups);
        return (moving ? 'W' : 'H') + chords + '/' + groups[0];
    }
    const labels = (readTask=false) => {
        const targets = core.frame().screen.targets;
        const text = targets.map(t => t.label + t.value);
        if (readTask) prompts.push(format(text, targets));
        return text;
    };
    const sectors = () => new Uint8Array(c.memory.buffer,c.sim_flash()+13*4096,8192);
    let boots=0, missed=0, completions=0;
    for (const [lesson,number,parts,part,octave,hearings,keys,protectedHalf,data] of rows) {
        const pair = Uint8Array.from(atob(data), ch => ch.charCodeAt(0));
        sectors().set(pair.subarray(0,8192));
        const mistake = 1 + lesson % 12;
        const previous = Number(number > mistake);
        const passed = number - 1 - previous;
        const lives = 3 - previous;
        const wrong = number === mistake && part+1 === parts;
        const prompt = 'Q'+number+'/'+(12+previous);
        let screen, i;
        const has = word => screen.includes(word);
        const count = word => screen.filter(t => t === word).length;
        const check = (ok,msg) => {
            if (!ok) throw Error([lesson,prompt,part,i,msg,JSON.stringify(screen)].join(' '));
        };
        for (i=0;i<keys.length;i++) {
            c.sim_boot(0);
            boots++;
            control(3,0,Math.round(master*1023/100));
            screen = labels();
            check(has('Resume') && has('Last '+lesson) && !has('Unsaved'), 'lost pause');
            tap(12);
            if (!i && octave) tap(octave > 0 ? 1 : 0);
            screen = labels(i === 0);
            check(has(prompt) && has(hearings === 1 ? 'Your turn' : 'Answer anytime'), 'prompt');
            check(has(['Hear again','No more hearings','One more time'][hearings]), 'hearing');
            if (parts > 1) check(has((part+1)+'/'+parts), 'part number');
            check(has('OCT-1') === (octave === -1) && has('OCT+1') === (octave === 1), 'OCT');
            check(count('\x01') === lives && count('\x03') === passed, 'score');
            check(count('\x07') === i && count('\x06') === keys.length-i, 'partial answer');
            tap(keys[i],1);
            screen = labels();
            check(has(prompt) && !has('Unsaved'), 'answer');
            if (i+1 < keys.length) check(count('\x07') === i+1, 'lost key');
        }
        if (wrong) {
            check(has('Wrong note') && has('Adds 1 question'), 'miss');
            missed++;
        } else if (part+1 < parts) {
            check(has('Part 1 of 2 right'), 'first part');
        } else {
            check(has(protectedHalf && passed === 5 ? 'First 6 complete' : 'Correct'), 'confirmation');
            if (passed === 11) completions++;
        }
        check(count('\x01') === lives - Number(wrong), 'wrong cost');
        check(count('\x03') === passed + Number(!wrong && part+1 === parts), 'dot');
        check(sectors().every((byte,j) => byte === pair[8192+j]), 'saved sectors differ');
        if (passed === 11 && !wrong && part + 1 === parts) {
            // Keep the actual upgraded sectors. The board checked the finished
            // and perfect marks on this same image after switching back on.
            c.sim_boot(0);
            control(3,0,Math.round(master*1023/100));
            screen = labels();
            check(has('Last '+lesson) && !has('Unsaved'), 'lost completed lesson');
            const cursor = screen.indexOf('\x08');
            check(cursor >= 0 && Number(screen[cursor+1]) === lesson % 465 + 1,
                  'lost next lesson');
            check(sectors().every((byte,j) => byte === pair[8192+j]), 'boot changed final marks');
        }
    }
    return [boots,missed,completions,prompts];
}"""


def run(browser, folder=RECORDS, *, prefix="", verified=None):
    context = browser.new_context(**WIDE)
    context.add_init_script(METER)
    errors = []
    context.on("weberror", lambda e: errors.append(str(e.error)))
    page = open_page(context)
    Learner(page).sees_chosen(1)
    expected, reviews = course_formats()
    seen = defaultdict(set)
    parts = keys = misses = completed = reused = 0
    for rows in batches(folder):
        # PLAY creates a new SDK core per batch. Reuse only an identical
        # batch on this browser and page in this run, including both sectors.
        digest = sha256(json.dumps(rows).encode()).digest() if verified is not None else None
        if verified is not None and digest in verified:
            boots, wrong, done, prompts = verified[digest]
            reused += len(rows)
        else:
            boots, wrong, done, prompts = page.evaluate(PLAY, rows)
            if verified is not None:
                verified[digest] = boots, wrong, done, prompts
        check_prompts(rows, prompts, expected, reviews, seen)
        assert boots == sum(len(row[6]) for row in rows)
        parts += len(rows)
        keys += boots
        misses += wrong
        completed += done
    context.close()
    assert not errors, errors
    assert misses == completed == 465
    assert seen == expected, {n: expected[n] - seen[n] for n in expected if expected[n] != seen[n]}
    print(f"{prefix}{sum(map(len, seen.values()))} lesson formats read on the LCD")
    if verified is not None:
        print(f"{prefix}{parts - reused} parts executed, {reused} identical in this browser")
    print(f"{prefix}{parts} parts, {keys} boots and keys, {misses} misses, {completed} completions", flush=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("folders", nargs="*", type=Path, default=[RECORDS],
                        help="Directory containing power.bin and scanner/power.bin")
    folders = parser.parse_args().folders

    def check_power(name, browser):
        verified = {} if len(folders) > 1 else None
        for folder in folders:
            run(browser, folder, prefix=f"{name} {folder} ", verified=verified)

    run_browsers(check_power)
