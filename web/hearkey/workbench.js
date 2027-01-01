/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * What the Workbench of the manufacturer cannot know about HearKey-1. Its own script,
 * sdk/Simulator.js, runs the panel, the display, the sound and the memory.
 */
(() => {
'use strict';

const $ = id => document.getElementById(id);
const panel = $('sim-device');

function addText(id, role, place) {
  const text = document.createElement('p');
  Object.assign(text, {id, role});
  place.before(text);
  return text;
}

/* The Workbench constructs the preview after its asynchronous asset check. The audio
 * thread receives a snapshot of that preview. A saved attempt already owns its music. */
globalThis.FM1SimulatorCore = class extends globalThis.FM1SimulatorCore {
  constructor(...args) {
    super(...args);
    this.c.hearkey_seed(crypto.getRandomValues(new Uint32Array(1))[0]);
  }
};

const {SELECT, K1, OCTAVE_DOWN, OCTAVE_UP, SEL, HOME, PLAY, PLAY_HOLD_MS, LOWEST_KEY, TRIAL, SHORT_COURSE, COLORS} = /*PANEL*/;
const knobs = TRIAL ? [-1, SELECT] : [-1, SELECT, K1];
const button = index => panel.querySelector(`[data-button="${index}"]`);
const piano = [...panel.querySelectorAll('.piano-key')];
const names = 'C C# D D# E F F# G G# A A# B'.split(' ');
const lit = control => control.classList.contains('lit');

let pitches;
/*STANDALONE*/

function nameKeys() {
  const shift = Number(lit(button(OCTAVE_UP))) - Number(lit(button(OCTAVE_DOWN)));
  for (const key of piano) {
    const note = LOWEST_KEY + Number(key.dataset.key) + names.length * shift;
    const octave = Math.floor(note / names.length) - 1;
    const pitch = names[note % names.length] + octave;
    const label = pitches?.[key.dataset.key];
    if (label && label.textContent !== pitch) label.textContent = pitch;
    const name = pitch + (lit(key) ? ', lit' : '');
    if (key.ariaLabel !== name) key.ariaLabel = name;
  }
}
const lamps = new MutationObserver(nameKeys);
for (const key of [...piano, button(OCTAVE_UP), button(OCTAVE_DOWN)])
  lamps.observe(key, {attributes: true, attributeFilter: ['class']});
document.addEventListener('fm1-language-change', nameKeys);
nameKeys();

/* Keep the native LCD in view and include PLAY whenever the viewport permits. */
const scroll = panel.closest('.device-scroll');
const hint = addText('panel-scroll', 'note', scroll);
// The Workbench normally places this warning below the entire instrument.
// Keep it visible without changing the panel position during a key press.
const warning = $('sim-storage-warning');
function placeWarning() {
  if (warning.hidden) return;
  const lcd = $('sim-screen').getBoundingClientRect();
  warning.classList.toggle('below', lcd.top < warning.offsetHeight && lcd.bottom > 0);
}
new MutationObserver(placeWarning).observe(warning, {attributes: true, attributeFilter: ['hidden']});
placeWarning();
window.addEventListener('scroll', placeWarning, {passive: true});
window.addEventListener('resize', placeWarning);

function centerPanel() {
  const lcd = $('sim-screen').getBoundingClientRect();
  const start = lcd.left - scroll.getBoundingClientRect().left + scroll.scrollLeft;
  const span = button(PLAY).getBoundingClientRect().right - lcd.left;
  const width = scroll.clientWidth;
  hint.hidden = scroll.scrollWidth <= width;
  hint.textContent = width >= span ? 'Scroll sideways for more keys and controls.'
                                  : 'Scroll right for PLAY and left for SELECT.';
  scroll.scrollLeft = start - (width - (width >= span ? span : lcd.width)) / 2;
  return width < span;
}

// On the website the same page contains the introduction and installation instructions.
// Loading or resizing it must not pull the reader away from either section.
function positionPanel() {
  const narrow = centerPanel();
  if (hint.hidden) return;
  const box = $('sim-screen').getBoundingClientRect();
  const top = hint.getBoundingClientRect().top;
  if (narrow && top < 0 && box.bottom - top <= innerHeight)
    window.scrollBy(0, Math.floor(top));
  else if (box.top < 0 || box.bottom > innerHeight)
    window.scrollBy(0, box.top - Math.max(0, (innerHeight - box.height) / 2));
}
// Keep an active finger on its key. The standalone simulator can also
// scroll vertically, while the project page owns its reading position.
let resizePending = false;
function resizePanel() {
  resizePending = contacts.size > 0;
  if (resizePending || !panel.getClientRects().length) return;
  if (pitches) positionPanel();
  else centerPanel();
}
new ResizeObserver(resizePanel).observe(scroll);
if (pitches) window.addEventListener('resize', resizePanel);
button(PLAY).addEventListener('click', positionPanel);
button(PLAY).addEventListener('pointerup', positionPanel);
centerPanel();

/* Reaching for a distant key can hide the verdict. Keep the keys under the
 * fingers until the last release, even if the next question has started. */
const contacts = new Set();
let verdict = false, showVerdict = false;
function revealVerdict() {
  if (!showVerdict || contacts.size) return;
  showVerdict = false;
  const lcd = $('sim-screen').getBoundingClientRect();
  const strip = scroll.getBoundingClientRect();
  const left = strip.left + scroll.clientLeft, top = strip.top + scroll.clientTop;
  if (lcd.left < Math.max(0, left) || lcd.right > Math.min(innerWidth, left + scroll.clientWidth) ||
      lcd.top < Math.max(0, top) || lcd.bottom > Math.min(innerHeight, top + scroll.clientHeight))
    positionPanel();
}
panel.addEventListener('pointerdown', event => contacts.add(event.pointerId), true);
for (const type of ['pointerup', 'pointercancel']) {
  window.addEventListener(type, event => {
    contacts.delete(event.pointerId);
    if (resizePending) resizePanel();
    revealVerdict();
  }, true);
}
window.addEventListener('blur', () => {
  contacts.clear();
  if (resizePending) resizePanel();
  revealVerdict();
});

const isMistake = line => /^(Wrong note|Wrong direction|Not the lowest|Bass first)$/.test(line);

function followVerdict(lines) {
  const ended = lines.includes('Your answer') || lines.includes('Hear the answer') ||
                (SHORT_COURSE && lines.some(line => isMistake(line) ||
                  (line.includes('♪') && !line.includes('_')))) ||
                lines.includes('Hear an excerpt') ||
                lines.some(line => /^(Lesson|Section|Course) (failed|complete)$/.test(line));
  if (ended && !verdict && !hint.hidden) showVerdict = true;
  verdict = ended;
  revealVerdict();
}

/* The Workbench defers the first PLAY while audio starts. HOME or a turn
 * of a lesson selector supersedes it, even though the SDK page stays the
 * same. Release the queued press before it can overwrite a saved attempt. */
function cancelStartingPlay() {
  if ($('sim-start').disabled && !button(PLAY).disabled) $('sim-panic').click();
}
const home = button(HOME);
home.addEventListener('pointerdown', event => {
  if (event.button === 0 || event.button === 2) cancelStartingPlay();
}, true);
home.addEventListener('keydown', event => {
  if (!event.repeat && ['Enter', 'Space'].includes(event.code)) cancelStartingPlay();
}, true);
home.addEventListener('click', event => {
  if (!event.detail) cancelStartingPlay();
}, true);
// Only an actual detent changes the angle, for all five ways of turning a dial.
const selection = new MutationObserver(cancelStartingPlay);
for (const index of knobs.filter(index => index >= 0))
  selection.observe(panel.querySelector(`[data-encoder="${index}"]`),
                    {attributes: true, attributeFilter: ['style']});

/* The engine rewrites its hidden startup label on every update. Only the
 * audio state changes during practice. Keep that message live on its own. */
const audioState = $('sim-audio-state');
audioState.parentElement.removeAttribute('role');
audioState.setAttribute('role', 'status');

/* The status line of the Workbench explains its editor. Only its messages about the browser and
 * the sound matter here. */
const PROBLEM = /浏览器|音频|声音暂时中断|预览环境|校验失败/;
const problem = addText('sound-problem', 'alert', panel.parentElement);

function reportProblem() {
  const isProblem = PROBLEM.test(FM1I18n.sourceText($('sim-status')));
  problem.hidden = !isProblem;
  problem.textContent = isProblem
    ? 'There is no sound. Press PLAY to try again, or reload the page.' : '';
}
new MutationObserver(reportProblem).observe($('sim-status'), {childList: true});
reportProblem();

/* The display for people who cannot see it. The Workbench names every text on it, cut after 16
 * characters. */
const PICTURES = {
  '\x01': '♥', '\x02': '♡', '\x03': '●', '\x04': '○', '\x05': '·', '\x06': '_',
  '\x07': '♪', '\x08': '▶', '\x0b': 'lit key', '\x0c': '–', '\x0e': '±', '\x0f': '– –', '~': '♭',
};
const CUT = 16, SEPARATOR = ' / '.length;
const display = addText('display', 'none', panel.parentElement);
display.hidden = true;
const reading = addText('reading', 'status', panel.parentElement);
reading.lang = 'en';

/* The SDK queues the first PLAY until audio is ready. Measure that press
 * from contact, including startup. If a full hold ends before the firmware
 * has seen it, overlap the release with a second owner of the same button.
 * The SDK sends only one down/up pair. A tap never gets extended. */
if (SHORT_COURSE) {
  const play = button(PLAY);
  const paused = () => display.textContent.includes('Resume');
  let pending;
  function down(event) {
    if (event.repeat || event.shiftKey || (event.type === 'keydown' && !['Space', 'Enter'].includes(event.code)) ||
        !paused() || !$('sim-start').disabled ||
        !play.classList.contains('held')) return;
    pending = {contact: event.code ?? event.pointerId, start: event.timeStamp};
  }
  function up(event) {
    if (!pending || pending.contact !== (event.code ?? event.pointerId)) return;
    const elapsed = event.timeStamp - pending.start;
    pending = undefined;
    if (elapsed < PLAY_HOLD_MS || !paused() || !play.classList.contains('held')) return;
    const code = event.code === 'Enter' ? 'Space' : 'Enter';
    const monitor = new MutationObserver(() => {
      if (paused() && problem.hidden && play.classList.contains('held')) return;
      monitor.disconnect();
      window.dispatchEvent(new KeyboardEvent('keyup', {code}));
    });
    monitor.observe(display, {childList: true});
    monitor.observe(problem, {attributes: true, attributeFilter: ['hidden']});
    monitor.observe(play, {attributes: true, attributeFilter: ['class']});
    play.dispatchEvent(new KeyboardEvent('keydown', {code}));
    pending = undefined;
  }
  // Record after the SDK starts audio, and check before it releases PLAY.
  play.addEventListener('pointerdown', down);
  play.addEventListener('keydown', down);
  window.addEventListener('pointerup', up, true);
  window.addEventListener('keyup', up, true);
  window.addEventListener('blur', () => { pending = undefined; });
  play.addEventListener('pointercancel', () => { pending = undefined; });
}

// A chord on the LCD has no spaces. The row already separates successive groups.
function spokenNotes(text) {
  return text.replace(/([A-G])(?=[A-G])/g, '$1 ')
    .replaceAll('♭', ' flat ').replaceAll('#', ' sharp ').trim();
}

function speak(line) {
  const count = (run, mark) => run.split(mark).length - 1;
  return line.replace(/[♥♡](?: [♥♡])*/g, run => {
    const left = count(run, '♥');
    return left + (left === 1 ? ' heart left' : ' hearts left');
  }).replace(/[●○·](?: [●○·])*/g, run => count(run, '●') + ' of ' + run.split(' ').length + ' right')
    .replace(/_(?: _)*/g, run => run === '_' ? 'one blank' : count(run, '_') + ' blanks')
    .replace(/–(?: –)*/g, run => 'listen only to ' + (run === '–' ? 'one chord' : count(run, '–') + ' chords'))
    .replace(/♪(?: ♪)*/g, run => count(run, '♪') + ' accepted').replaceAll('▶', 'selected');
}

function describe(row, correction, continuation, bassFirst) {
  const slot = text => text === '_' || text === '♪';
  const chords = correction && row.some(({text}) => /[A-G][♭#]?[A-G]/.test(text));
  const words = row.map(({text, color, left}, i) => {
    const previous = row[i - 1];
    const gap = previous ? left - previous.left - previous.width : 0;
    // Allow for rounding of the percentages used for Workbench positions.
    if (correction) {
      const step = previous && previous.width / previous.text.length;
      const split = previous ? gap > (chords || bassFirst ? 0.75 : 1.1) * step : continuation;
      return (split ? 'then ' : '') + (color === COLORS.CAUTION ? 'missed ' : '') + spokenNotes(text);
    }
    if (/^(Part )?\d+\/\d+$/.test(text)) return 'part ' + text.replace(/^Part /, '').replace('/', ' of ');
    if (color === COLORS.QUIET && (text === 'PLAY' || text === 'SEL')) return text + ' unavailable';
    if (SHORT_COURSE && (text === 'SELECT' || text === 'KNOB 1')) return 'Turn ' + text + ' to browse';
    if (text.startsWith('–') && previous && slot(previous.text)) return 'then ' + text;
    if (!slot(text)) return text;
    const mark = color === COLORS.ACCENT ? '♪' : '_';
    const split = previous && (previous.text.startsWith('–') ||
      (slot(previous.text) && gap > 0.25 * previous.width));
    return split ? 'then ' + mark : mark;
  });
  return speak(words.join(' '));
}

const readName = name => [...name.slice(0, Math.min(CUT, name.length - SEPARATOR)) +
                          name.slice(CUT + SEPARATOR)]
  .map(character => PICTURES[character] || character).join('');

function readDisplay() {
  const rows = new Map();
  for (const target of $('sim-lcd-targets').querySelectorAll('[data-lcd-edit]')) {
    const {top, left, width} = target.style;
    if (!rows.has(top)) rows.set(top, []);
    const text = readName(target.ariaLabel);
    // Workbench IDs are action:index:owner. The last field carries the LCD color.
    const color = Number(target.dataset.lcdEdit.split(':')[2]);
    rows.get(top).push({left: parseFloat(left), width: parseFloat(width), text, color});
  }
  const ordered = [...rows].sort(([a], [b]) => parseFloat(a) - parseFloat(b))
    .map(([, texts]) => texts.sort((a, b) => a.left - b.left));
  const lines = ordered.map(row => row.map(({text}) => text).join(' '));
  if (display.textContent !== lines.join('\n')) {
    display.textContent = lines.join('\n');
    followVerdict(lines);
  }
  const answer = lines.findIndex(line => line === 'Hear the answer' || line === 'Hear an excerpt');
  const progress = lines.findIndex(line => /^Q\d+\//.test(line));
  const mistake = lines.findIndex(isMistake);
  const names = ordered.map((row, i) => ((answer >= 0 && i > answer && i < progress) ||
    (mistake > progress && progress >= 0 && i > mistake)) &&
    row.every(({color}) => color === COLORS.PITCH || color === COLORS.CAUTION));
  const words = ordered.map((row, i) => describe(row, names[i], names[i - 1], lines[mistake] === 'Bass first')).join('\n');
  if (reading.textContent !== words) reading.textContent = words;
}
new MutationObserver(readDisplay).observe($('sim-lcd-targets'), {
  childList: true, subtree: true, attributeFilter: ['aria-label'],
});
readDisplay();

})();
