/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Input aids for the standalone review page only. The website uses the SDK controls.
 */
const KEYS = /*KEYS*/;
const USED = [
  ...knobs.map(index => `[data-encoder="${index}"]`),
  ...[OCTAVE_DOWN, OCTAVE_UP, SEL, HOME, PLAY].map(index => `[data-button="${index}"]`),
].join();

for (const control of panel.querySelectorAll('.encoder, .panel-button'))
  control.inert = !control.matches(USED) && !control.querySelector(USED);

/* Keep the map outside the instrument. Its rows follow the manufacturer's keys. */
const map = document.createElement('div');
map.id = 'computer-keys';
map.setAttribute('aria-label', 'Computer keys and notes');
map.setAttribute('role', 'group');
panel.after(map);
const punctuation = {Comma: ',', Period: '.', Slash: '/', Semicolon: ';', Quote: "'"};
pitches = piano.map(key => {
  const code = KEYS[key.dataset.key];
  const pair = document.createElement('span');
  const shortcut = document.createElement('kbd');
  const pitch = document.createElement('span');
  shortcut.textContent = punctuation[code] || code.replace(/^(Key|Digit)/, '');
  pair.append(shortcut, pitch);
  pair.className = key.classList.contains('black') ? 'black' : 'white';
  map.append(pair);
  key.setAttribute('aria-keyshortcuts', shortcut.textContent);
  return pitch;
});
new ResizeObserver(() => {
  const origin = map.getBoundingClientRect().left;
  for (const key of piano) {
    const box = key.getBoundingClientRect();
    pitches[key.dataset.key].parentElement.style.left = (box.left - origin + box.width / 2) + 'px';
  }
}).observe(panel);

/* A dial has one drag origin. A second touch can have implicit pointer capture
 * even if its pointerdown never reaches the manufacturer's handler. */
for (const dial of panel.querySelectorAll('.dial')) {
  let finger;
  function followFirst(event) {
    if (event.type === 'pointerdown' && event.button === 0 && finger === undefined)
      finger = event.pointerId;
    if (finger !== event.pointerId) {
      event.stopImmediatePropagation();
      return;
    }
    if (event.type !== 'pointerdown' && event.type !== 'pointermove') finger = undefined;
  }
  for (const type of ['pointerdown', 'pointermove', 'pointerup', 'pointercancel', 'lostpointercapture'])
    dial.addEventListener(type, followFirst, {capture: true});
}

/* A trackpad sends many small movements. As on the display of the Workbench, a notch of a wheel
 * or 40 pixels are one step. */
const PIXELS_PER_STEP = 40, PAUSE = 250;
let pixels = 0, direction = 0, lastMovement = 0, lastDial;

panel.addEventListener('wheel', event => {
  const dial = event.target.closest('.dial');
  if (!dial || event.ctrlKey || event.metaKey || Math.abs(event.deltaX) > Math.abs(event.deltaY))
    return;
  event.preventDefault();
  event.stopPropagation();
  const sign = Math.sign(event.deltaY);
  if (dial !== lastDial || sign !== direction || event.timeStamp - lastMovement > PAUSE) pixels = 0;
  lastDial = dial;
  direction = sign;
  lastMovement = event.timeStamp;
  pixels += Math.abs(event.deltaY);
  if (!sign || !event.deltaMode && pixels < PIXELS_PER_STEP) return;
  pixels = 0;
  const [back, forward] = dial.parentElement.querySelectorAll('.detents button');
  (sign < 0 ? forward : back).click();
}, {capture: true, passive: false});

/* Only the Tab key chooses a control, so Space remains PLAY after a click. */
panel.closest('.performance-stage').addEventListener('click', event => {
  if (event.detail) document.activeElement.blur();
});

/* The Workbench sends a tap for a global Space. Use its own hold handler so a
 * long press can restart a paused lesson. The normal keyup and blur handlers release it. */
window.addEventListener('keydown', event => {
  if (event.code !== 'Space' || event.ctrlKey || event.metaKey || event.altKey ||
      event.target.closest('button, input, select, textarea, summary, a, [contenteditable]') ||
      document.querySelector('dialog[open]')) return;
  event.preventDefault();
  event.stopImmediatePropagation();
  if (!event.repeat) button(PLAY).dispatchEvent(new KeyboardEvent('keydown', {code: 'Space'}));
}, {capture: true});

/* In the Workbench Esc cuts off all sound. Here HOME does that and stops the lesson too. */
window.addEventListener('keydown', event => {
  if (event.code !== 'Escape' || document.querySelector('dialog[open]')) return;
  event.stopImmediatePropagation();
  if (event.repeat) return;
  if (panel.contains(document.activeElement)) document.activeElement.blur();
  button(HOME).dispatchEvent(new KeyboardEvent('keydown', {code: 'Enter'}));
  window.dispatchEvent(new KeyboardEvent('keyup', {code: 'Enter'}));
}, {capture: true});
