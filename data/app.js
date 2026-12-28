// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
// BaroBumper web interface – no external files, chart drawn on canvas.
'use strict';

const WINDOW_MS = 10000;        // live chart
const LEARN_WINDOW_MS = 20000;  // chart while recording and during a trial
const KEEP_MS = 60000;          // samples kept, for the learning result

const $ = id => document.getElementById(id);

// ---------- Tabs ----------
function showTab() {
  let name = location.hash.slice(1);
  if (!$('tab-' + name)) name = 'live';
  document.querySelectorAll('#tabs a').forEach(a => a.classList.toggle('active', a.dataset.tab === name));
  document.querySelectorAll('.tab').forEach(s => s.classList.toggle('active', s.id === 'tab-' + name));
}
window.addEventListener('hashchange', showTab);
showTab();

// ---------- Data ----------
const samples = [];  // {t: ms (device), p: Pa, z: zero point Pa (0 = none), h: threshold Pa}
let frozen = null;   // copy of the samples while the live chart is paused

// Header: u8 type, u8 n, u16 rate, u8 state, u8 0, u16 threshold, u32 zero
// then n x {u32 ms, u32 pa}
const HEADER_LEN = 12;

function addSamples(view) {
  const n = view.getUint8(1);
  const rate = view.getUint16(2, true);
  const h = view.getUint16(6, true), z = view.getUint32(8, true);
  for (let i = 0; i < n; i++) {
    const o = HEADER_LEN + i * 8;
    const t = view.getUint32(o, true);
    if (samples.length && t < samples[samples.length - 1].t) samples.length = triggerTimes.length = 0;  // device restarted
    samples.push({ t, p: view.getUint32(o + 4, true), z, h });
  }
  if (samples.length) {
    const tEnd = samples[samples.length - 1].t;
    let cut = 0;
    while (cut < samples.length && samples[cut].t < tEnd - KEEP_MS) cut++;
    if (cut) samples.splice(0, cut);
    if (!frozen) document.getElementById('pa').textContent = samples[samples.length - 1].p;
  }
  if (!frozen) document.getElementById('rate').textContent = rate;
}

// ---------- State ----------
const STATES = [
  ['free', 'frei', 'Ausgang hochohmig'],
  ['triggered', 'ausgelöst', 'Ausgang zieht nach Masse'],
  ['fault', 'Sensorfehler', 'Keine gültigen Messwerte, Ausgang zieht nach Masse'],
];
let shownState = '';
let deviceState = -1;  // index in STATES, -1 = no connection

function showState(cls, text, sub) {
  if (shownState === text + sub) return;
  shownState = text + sub;
  document.getElementById('state').className = 'state ' + cls;
  document.getElementById('state-text').textContent = text;
  document.getElementById('state-sub').textContent = sub;
}

function updateState(view) {
  deviceState = view.getUint8(4);
  const [cls, text, sub] = STATES[deviceState] || ['unknown', '–', ''];
  const noZero = view.getUint32(8, true) === 0;
  showState(cls, t(text), t(cls === 'triggered' && noZero ? 'Nullpunkt wird gesetzt …' : sub));
}

// ---------- Settings ----------
const cfgForm = $('cfg');
const FIELDS = { thr: 'Pa', hold: 'ms', track: 's' };
const STEP = { thr: 10, hold: 50, track: 1 };  // of the − and + buttons
const SETS = { own: 'Eigene', learned: 'Gelernt' };

let cfg = null;  // last message: active, own, learned (null = nothing learned), min, max, def
const edited = new Set();  // own values that differ from the stored ones, never overwritten by messages
let saving = false;

const valuesText = c => Object.keys(FIELDS).map(k => `${c[k]} ${FIELDS[k]}`).join(', ');

// Selects a set in a group of two radio buttons, "Gelernt" only if it exists.
function showChoice(id, set) {
  for (const r of document.querySelectorAll(`#${id} input`)) {
    r.checked = r.value === set;
    r.disabled = r.value === 'learned' && !cfg.learned;
  }
}

// Fields of the own set. A field in use is left alone as well, unless all = true.
function showOwn(all) {
  for (const k in FIELDS) {
    const f = $('f-' + k);
    if (f.value === String(cfg.own[k])) edited.delete(k);
    if (!edited.has(k) && (all || document.activeElement !== f)) f.value = cfg.own[k];
    f.classList.toggle('edited', edited.has(k));
  }
  $('unsaved').hidden = !edited.size;
  $('save').disabled = $('discard').disabled = saving;
}

function showCfg(m) {
  if (!cfg || cfg.active !== m.active) {
    attinySet = m.active;
    for (const id of ['cfg-msg', 'more-msg']) if ($(id).dataset.saved) messageIn(id)(true, '');  // no longer true
  }
  cfg = m;
  if (!cfg.learned) attinySet = 'own';
  $('sets').className = `sets ${m.active}-active`;
  for (const b of document.querySelectorAll('.set')) {
    const set = b.dataset.set, on = set === m.active;
    b.setAttribute('aria-pressed', on);
    b.disabled = !m[set];
    b.lastElementChild.textContent = t(on ? '● aktiv' : m[set] ? 'aktivieren' : 'noch nichts gelernt');
  }
  $('copy').disabled = !m.learned;
  if (m.active === 'learned' && asking) {
    asking = 0;
    showLearn(learn);
  }
  for (const k in FIELDS) {
    const f = $('f-' + k);
    f.min = m.min[k]; f.max = m.max[k];
    $('g-' + k).textContent = m.learned ? `${m.learned[k]} ${FIELDS[k]}` : '–';
    $('r-' + k).textContent =
      t('Erlaubt {0} bis {1} {2}, Standard {3} {2}.', m.min[k], m.max[k], FIELDS[k], m.def[k]);
  }
  showOwn();
  showAttinyValues();
}

const messageIn = id => (ok, text) => {
  $(id).className = 'msg ' + (ok ? 'ok' : 'bad');
  $(id).textContent = text;
  delete $(id).dataset.saved;
};
const cfgMessage = messageIn('cfg-msg');
const moreMessage = messageIn('more-msg');

async function post(url, okText, body, show = cfgMessage) {
  try {
    const r = await api(url, { method: 'POST', body });
    const text = await r.text();
    show(r.ok, r.ok ? okText : text);
    return r.ok;
  } catch (e) {
    show(false, t('Keine Verbindung zum BaroBumper.'));
    return false;
  }
}

// Own values are stored. Tells whether they are in use, otherwise offers it.
function showSaved(id, own) {
  const show = messageIn(id);
  if (cfg.active === 'own') {
    show(true, t(testing() ? 'Gespeichert: {0}. Gilt nach dem Test.' : 'Gespeichert: {0}. Gilt ab sofort.', valuesText(own)));
  } else {
    show(true, t('Gespeichert, aber nicht aktiv: {0}.', valuesText(own)));
    $(id).className = 'msg inactive';
    const b = element('button', '', $(id), { type: 'button', textContent: t('Eigene aktivieren') });
    b.addEventListener('click', () => activate('own', show));
  }
  $(id).dataset.saved = '1';
}
// Result of a request that stores own values
const savedIn = (id, own) => (ok, text) => (ok ? showSaved(id, own) : messageIn(id)(false, text));

async function activate(set, show) {
  const unsaved = set === 'own' && edited.size ? ' ' + t('Es gelten die zuletzt gespeicherten Werte, nicht die geänderten.') : '';
  return post('/api/active', t('„{0}“ ist jetzt aktiv.', t(SETS[set])) + unsaved, new URLSearchParams({ set }), show);
}

for (const b of document.querySelectorAll('.set')) {
  b.addEventListener('click', () => { if (cfg && cfg.active !== b.dataset.set) activate(b.dataset.set); });
}
for (const b of document.querySelectorAll('button.help')) {
  b.addEventListener('click', () => {
    const row = $(b.getAttribute('aria-controls'));
    row.hidden = !row.hidden;
    b.setAttribute('aria-expanded', !row.hidden);
  });
}

// Calls fn once per click or key press, and again and again while held down.
// Counting on release, so that scrolling from the button changes nothing.
function holdable(button, fn) {
  let timer = 0, n = 0;
  const stop = () => clearTimeout(timer);
  const repeat = () => {
    if (button.disabled || !button.offsetParent) return;
    fn();
    timer = setTimeout(repeat, ++n < 10 ? 120 : 50);
  };
  button.addEventListener('pointerdown', ev => {
    stop();
    n = 0;
    if (ev.button) return;
    button.setPointerCapture(ev.pointerId);  // goes on even if the page moves below the pointer
    timer = setTimeout(repeat, 400);
  });
  for (const type of ['pointerup', 'pointercancel']) button.addEventListener(type, stop);
  window.addEventListener('blur', stop);
  button.addEventListener('contextmenu', ev => ev.preventDefault());  // long touch
  button.addEventListener('click', ev => { if (!n || !ev.detail) fn(); });  // detail 0 = keyboard
}

function editedField(k) {
  edited.add(k);
  cfgMessage(true, '');
  if (cfg) showOwn();
}

for (const b of document.querySelectorAll('button.step[data-for]')) {
  const k = b.dataset.for, f = $('f-' + k);
  holdable(b, () => {
    if (!cfg) return;
    const from = f.value === '' ? cfg.own[k] : Math.round(Number(f.value));
    f.value = Math.min(cfg.max[k], Math.max(cfg.min[k], from + b.dataset.dir * STEP[k]));
    editedField(k);
  });
}

for (const k in FIELDS) {
  $('f-' + k).addEventListener('input', () => editedField(k));
  $('f-' + k).addEventListener('blur', () => { if (cfg) showOwn(); });
}

// "Übernehmen" or Enter
cfgForm.addEventListener('submit', async ev => {
  ev.preventDefault();
  if (!cfg || saving || !edited.size) return;
  const typed = {}, own = {};
  for (const k in FIELDS) {
    const f = $('f-' + k);
    if (f.value === '' || !f.checkValidity()) {
      cfgMessage(false, t('Nicht gespeichert. Bitte eine ganze Zahl von {0} bis {1} {2} eingeben.', f.min, f.max, FIELDS[k]));
      f.focus();
      return;
    }
    typed[k] = f.value;
    own[k] = Number(f.value);
  }
  saving = true;
  showOwn();
  const ok = await post('/api/settings', '', new URLSearchParams(own), savedIn('cfg-msg', own));
  saving = false;
  if (ok) {
    cfg.own = own;
    for (const k in FIELDS) if ($('f-' + k).value === typed[k]) edited.delete(k);  // not if changed again meanwhile
  }
  showOwn();
});
$('discard').addEventListener('click', () => {
  if (!cfg) return;
  edited.clear();
  showOwn(true);
  cfgMessage(true, t('Änderungen verworfen.'));
});

// Replaces all own values. The device sends the new ones to all browsers,
// before or after this answer.
async function replaceOwn(url, own) {
  if (!await post(url, '', undefined, savedIn('more-msg', own))) return;
  cfg.own = own;
  edited.clear();
  cfgMessage(true, '');
  showOwn(true);
}

$('copy').addEventListener('click', () => {
  if (!cfg || !cfg.learned) return;
  if (!confirm(t('Eigene Werte ({0}) mit den gelernten ({1}) überschreiben?', valuesText(cfg.own), valuesText(cfg.learned)))) return;
  replaceOwn('/api/copy', cfg.learned);
});
$('defaults').addEventListener('click', () => {
  if (!cfg || !confirm(t('Alle drei eigenen Werte auf Standard zurücksetzen und speichern?'))) return;
  replaceOwn('/api/defaults', cfg.def);
});
$('zero').addEventListener('click', () => post('/api/zero', t('Nullpunkt wird neu gesetzt.'), undefined, moreMessage));

mayLeave = () => !edited.size ||
  confirm(t('Die geänderten Werte sind nicht gespeichert und gehen beim Umschalten der Sprache verloren. Trotzdem umschalten?'));

// ---------- Learning and trial ----------
// The device runs both and calculates mean, threshold and warnings; the page
// only shows its status, one step at a time, and sends requests.
const PRESSES_MAX = 8;
const THR_STEP = 10;     // Pa, of the − and + buttons
let learn = null;        // last status, null = no connection
let trial = null;        // last status of the trial, null = no connection
let learnView = null;    // finished: copy of the samples around the presses
let wantedPresses = 3;
let asking = 0;          // threshold just stored, question whether to activate it
let applying = false;    // being stored: the page waits for the result
let shownStep = -1;

const ACTIVE = ['rest', 'wait', 'press'];
const testing = () => !!(trial && trial.active);
const lastTime = () => (samples.length ? samples[samples.length - 1].t : 0);
const bit = (mask, i) => !!(mask >> i & 1);

// Messages are at the top, the buttons may be far below.
function learnMessage(ok, text) {
  messageIn('l-msg')(ok, text);
  if (text) $('l-msg').scrollIntoView({ block: 'nearest' });
}

const STEP_TITLES = ['Keine Verbindung', 'Wie oft drücken?', 'Aufnehmen', 'Auswählen und Schwelle einstellen', 'Testen', 'Gespeichert'];

function learnStep() {
  if (!learn) return 0;
  if (asking) return 5;
  if (learn.phase === 'done') return testing() ? 4 : 3;
  return learn.phase === 'idle' ? 1 : 2;
}

// Whole seconds left of a phase that started at learn.since (device time).
function secondsLeft(ms) {
  const past = Math.max(0, lastTime() - learn.since);
  return Math.max(0, Math.ceil((ms - past) / 1000));
}

const pressOf = () => t('Druck {0} von {1}:', learn.slot + 1, learn.count) + '\n';

// phase -> [css class, small line above, big text, line below]
const LEARN_TEXT = {
  rest: () => ['rest', t('Der Ruhedruck wird gemessen'), t('Nicht berühren'), t('noch {0} s', secondsLeft(learn.restMs))],
  wait: () => ['wait', '', pressOf() + t('jetzt drücken'), t('noch {0} s Zeit', secondsLeft(learn.waitMs))],
  press: () => ['press', '', pressOf() + t('loslassen'), t('Spitze {0} Pa', learn.cur[1])],
  restless: () => ['failed', t('Abgebrochen'), t('Zu unruhig'),
    t('Der Druck schwankte um {0} Pa, erlaubt sind {1} Pa. Erst drücken, wenn es angezeigt wird.', learn.noise, learn.noiseMax)],
  fault: () => ['failed', t('Abgebrochen'), t('Sensorfehler'), t('Keine gültigen Messwerte. Verkabelung prüfen.')],
  timeout: () => ['failed', t('Abgebrochen'), t('Zeit abgelaufen'),
    t('{0} s lang kein vollständiger Druck. Etwas kräftiger drücken und ganz loslassen.', learn.waitMs / 1000)],
};

// Recording one press again was aborted: the old values are still there.
const AGAIN_FAILED = {
  restless: t('Nicht wiederholt: Der Druck war zu unruhig. Erst bei „jetzt drücken“ drücken.'),
  fault: t('Nicht wiederholt: Der Sensor lieferte keine gültigen Werte.'),
  timeout: t('Nicht wiederholt: Es wurde kein vollständiger Druck erkannt.'),
};

function setText(id, text) {
  const el = $(id);
  if (el.textContent !== text) el.textContent = text;
}

function trialText() {
  const [cls, text] = STATES[deviceState] || ['', '–'];
  return [cls + ' flat', '', t(text), t('Nur ein Test, nicht gespeichert')];
}

// Big box. Called for every status and with every data packet (countdown, state).
function renderLearn() {
  if (applying) return;
  const [cls, step, text, sub] = shownStep === 2 ? LEARN_TEXT[learn.phase]() : shownStep === 4 ? trialText()
    : ['', '', '–', t('Lernen geht auf dem Gerät weiter. Ein Test endet nach 60 s ohne Verbindung.')];
  $('l-box').className = 'learn ' + cls;
  setText('l-step', step); setText('l-text', text); setText('l-sub', sub);
}

function element(tag, cls, parent, props = {}) {
  const e = Object.assign(document.createElement(tag), props);
  if (cls) e.className = cls;
  parent.append(e);
  return e;
}

for (let n = 1; n <= PRESSES_MAX; n++) {
  const label = element('label', '', $('l-count'));
  const r = element('input', '', label, { type: 'radio', name: 'count', value: n, checked: n === wantedPresses });
  label.append(n);
  r.addEventListener('change', () => { wantedPresses = n; });
}

// One request after the other, so that they arrive in order.
let learnQueue = Promise.resolve();
function learnPost(url, body, okText = '') {
  learnQueue = learnQueue.then(() => post(url, okText, body && new URLSearchParams(body), learnMessage));
  return learnQueue;
}

// Step 2: one circle per press
function showProgress() {
  $('l-progress').replaceChildren(...learn.peaks.map((p, i) => {
    const now = i === learn.slot;
    const li = document.createElement('li');
    li.className = now ? 'now' : p[1] ? 'ok' : '';
    li.textContent = p[1] && !now ? '✓' : i + 1;
    li.ariaLabel = t(now ? 'Druck {0}: jetzt' : p[1] ? 'Druck {0}: fertig' : 'Druck {0}', i + 1);
    return li;
  }));
}

// Steps 3 and 4. The rows stay the same elements, so that updates never disturb a click.
const rows = [];
for (let i = 0; i < PRESSES_MAX; i++) {
  const li = element('li', '', $('l-list')), press = i + 1;
  const head = element('div', 'press-head', li);
  const label = element('label', '', head);
  const box = element('input', '', label, { type: 'checkbox' });
  label.append(t('Druck {0}', press));
  const again = element('button', '', head, { type: 'button', textContent: t('Wiederholen'), ariaLabel: t('Druck {0} wiederholen', press) });
  const remove = element('button', '', head, { type: 'button', textContent: t('Löschen'), ariaLabel: t('Druck {0} löschen', press) });
  const level = element('div', 'press-level', li);
  const track = element('div', 'track', level);
  const bar = element('div', 'bar', track), limit = element('div', 'limit', track, { title: t('Schwelle') });
  const result = element('div', 'result', level);
  const pa = element('b', '', result), verdict = element('span', '', result);
  box.addEventListener('change', async () => {
    if (!await learnPost(box.checked ? '/api/learn/select' : '/api/learn/deselect', { press })) showLearn(learn);
  });
  again.addEventListener('click', () => learnPost('/api/learn/again', { press }));
  remove.addEventListener('click', () => learnPost('/api/learn/remove', { press }));
  rows.push({ li, box, again, remove, bar, limit, pa, verdict });
}

function showPresses() {
  const { peaks, thr } = learn, test = shownStep === 4;
  const top = Math.max(1, thr, ...peaks.map(p => p[1])) * 1.05;  // the line is always visible
  $('l-list').classList.toggle('compact', test);
  rows.forEach((r, i) => {
    const pa = i < learn.count ? peaks[i][1] : 0, on = bit(learn.sel, i), missed = bit(learn.missed, i);
    r.li.hidden = i >= learn.count || (test && !pa);
    if (r.li.hidden) return;
    r.li.className = (on ? '' : 'off ') + (missed ? 'missed' : '');
    r.box.checked = on;
    r.box.disabled = !pa;
    r.remove.hidden = !pa;
    r.bar.style.width = `${pa / top * 100}%`;
    r.limit.hidden = !thr;
    r.limit.style.left = `${thr / top * 100}%`;
    r.pa.textContent = pa ? `${pa} Pa` : t('gelöscht');
    r.verdict.textContent = !pa || !thr ? '' : t(missed ? 'löst nicht aus' : 'löst aus');
  });
}

function warnings() {
  const m = learn;
  if (!m.sel) return t('Kein Druck ausgewählt. Mindestens einer muss einen Haken haben.');
  const missed = m.peaks.map((p, i) => (bit(m.missed & m.sel, i) ? i + 1 : 0)).filter(Boolean);
  if (!missed.length) return '';
  const last = missed.length - 1;
  const list = last ? t('{0} und {1}', missed.slice(0, last).join(', '), missed[last]) : missed[0];
  if (missed.length > 1 && missed.length === m.peaks.filter((p, i) => bit(m.sel, i)).length) {
    return t('Keiner der gewählten Drücke würde auslösen. Schwelle kleiner stellen.');
  }
  if (shownStep === 3) {
    return t(last ? 'Druck {0} würden nicht auslösen. Schwelle kleiner stellen oder Haken entfernen.'
      : 'Druck {0} würde nicht auslösen. Schwelle kleiner stellen oder Haken entfernen.', list);
  }
  return t(last ? 'Druck {0} würden nicht auslösen. Schwelle kleiner stellen.'
    : 'Druck {0} würde nicht auslösen. Schwelle kleiner stellen.', list);
}

// Threshold: the slider holds the value the user sees. While it moves, only
// the newest value is sent; afterwards it follows the device again.
const range = $('l-range');
let thrBusy = false;       // changed here, not confirmed yet
let thrSending = null;     // promise while sending
let thrTimer = 0;

function showThreshold() {
  const m = learn, none = !m.sel;
  if (thrBusy && !thrSending && Number(range.value) === m.thr) thrBusy = false;
  if (!none) {
    const value = thrBusy ? range.value : m.thr;
    range.min = m.lo; range.max = m.hi;
    range.value = value;
  }
  range.disabled = $('l-minus').disabled = $('l-plus').disabled = none;
  const v = Number(range.value);
  setText('l-thr', none ? '–' : `${v} Pa`);
  setText('l-pct', none ? '' : t('{0} % vom Mittelwert', Math.round(v / m.mean * 100)));
  setText('l-mean', none ? '' : t('Mittelwert: {0} Pa', m.mean));
  const limit = none ? '' : v === m.thrMax ? t('Das ist der höchste erlaubte Wert.')
    : cfg && v === cfg.min.thr ? t('Das ist der kleinste erlaubte Wert.')
    : v === m.floor ? t('Weniger geht nicht, sonst löst das Rauschen aus (±{0} Pa).', m.noise) : '';
  setText('l-limit', limit);
  $('l-limit').hidden = !limit;
}

async function sendThreshold() {
  let ok, sent;
  do {
    sent = range.value;
    ok = await learnPost('/api/learn/threshold', { thr: sent });
  } while (ok && range.value !== sent);
  thrSending = null;
  const release = () => {
    thrBusy = false;
    if (learn && learn.phase === 'done') showThreshold();
  };
  clearTimeout(thrTimer);
  if (ok) thrTimer = setTimeout(() => { if (!thrSending) release(); }, 500);  // the status follows at once
  else release();
}

function thresholdChanged() {
  thrBusy = true;
  if (!thrSending) thrSending = sendThreshold();
  showThreshold();
}

range.addEventListener('input', thresholdChanged);
for (const [id, dir] of [['l-minus', -1], ['l-plus', 1]]) {
  holdable($(id), () => {
    range.value = Number(range.value) + dir * THR_STEP;  // limited by min and max
    thresholdChanged();
  });
}

function showLearn(m) {
  learn = m;
  if (applying) return;
  const step = learnStep(), changed = step !== shownStep;
  const phase = m ? m.phase : '', running = ACTIVE.includes(phase);
  shownStep = step;
  $('l-set').classList.toggle('tight', step === 4);
  if (changed) {
    if (step === 2 || step === 4) learnMessage(true, '');
    for (const e of document.querySelectorAll('#tab-lernen [data-step]')) e.hidden = !e.dataset.step.split(' ').includes(String(step));
    $(step === 4 ? 'l-live' : 'l-presses').after($('l-set'), $('l-warn'));  // on trial close to state and curve
    setText('l-nr', step ? t('Schritt {0} von 4', Math.min(step, 4)) : '');
    [...$('l-dots').children].forEach((e, i) => e.classList.toggle('on', i < step));
    // State, curve and (on trial) threshold belong together on the screen
    const end = $(step === 4 ? 'l-set' : 'l-live').getBoundingClientRect().bottom;  // 0 if hidden
    if ($('l-head').getBoundingClientRect().top < 0 || end > innerHeight) $('l-head').scrollIntoView();
  }
  setText('l-title', step === 2 && m.again ? t('Druck {0} wiederholen', m.slot + 1) : t(STEP_TITLES[step]));

  if (step === 2) {
    $('l-progress').hidden = !running;
    $('l-retry').hidden = running;
    setText('l-cancel', t(running ? 'Abbrechen' : 'Zurück'));
    showProgress();
  }
  const done = step === 3 || step === 4;
  if (done) {
    showPresses();
    showThreshold();
    $('l-test').disabled = $('l-apply').disabled = $('l-apply-now').disabled = !m.usable;
    if (!learnView) {
      const times = m.peaks.filter(p => p[1]).map(p => p[0]);
      const from = Math.max(Math.min(...times, m.since - WINDOW_MS + 2000) - 2000, m.since - KEEP_MS);
      learnView = { from, to: m.since, data: samples.filter(s => s.t >= from && s.t <= m.since) };
    }
  } else {
    learnView = null;
  }
  const warning = done ? warnings() : '';
  setText('l-warn', warning);
  $('l-warn').hidden = !warning;
  const note = step !== 3 ? '' : AGAIN_FAILED[m.failed] || (trial && trial.lost
    ? t('Der Test wurde beendet, weil 60 s lang keine Seite verbunden war. Es gelten wieder die vorherigen Werte.') : '');
  setText('l-note', note);
  $('l-note').hidden = !note;
  setText('l-stored', String(asking));
  renderLearn();
}

const triggerTimes = [];  // device time of the triggers during trials, for the curve

function showTrial(m) {
  trial = m;
  if (testing() && m.n && m.at !== triggerTimes[triggerTimes.length - 1]) {
    triggerTimes.push(m.at);
    if (triggerTimes.length > 100) triggerTimes.shift();
  }
  if (testing()) {
    setText('t-peak', m.peak ? String(m.peak) : '–');
    setText('t-count', String(m.n));
    setText('trial-thr', String(m.thr));
  }
  $('trial-note').hidden = !testing();
  showLearn(learn);
}

$('l-start').addEventListener('click', () => learnPost('/api/learn/start', { count: wantedPresses }));
$('l-retry').addEventListener('click', () => learnPost('/api/learn/start', { count: learn.count }));
$('l-cancel').addEventListener('click', () => learnPost('/api/learn/cancel'));
$('l-reset').addEventListener('click', () => {
  if (confirm(t('Alle Drücke verwerfen und neu beginnen?'))) learnPost('/api/learn/cancel');
});
$('l-test').addEventListener('click', async () => {
  await thrSending;
  learnPost('/api/test/start');
});
$('l-back').addEventListener('click', () => {
  learnPost('/api/test/stop', undefined, t('Test beendet. Es gilt wieder „{0}“ mit {1} Pa.', t(SETS[cfg.active]), cfg[cfg.active].thr));
});

$('t-reset').addEventListener('click', () => learnPost('/api/test/reset'));

async function applyThreshold() {
  if (!cfg || !learn || !learn.usable || applying) return;
  applying = true;
  await thrSending;
  const thr = Number(range.value);  // what the user sees
  const ok = await learnPost('/api/learn/apply', { thr });
  applying = false;
  const active = cfg.active === 'learned';
  asking = ok && !active ? thr : 0;
  showLearn(learn);
  if (ok && active) learnMessage(true, t('Schwelle {0} Pa ist unter „Gelernt“ gespeichert und aktiv.', thr));
}
$('l-apply').addEventListener('click', applyThreshold);
$('l-apply-now').addEventListener('click', applyThreshold);
$('l-activate').addEventListener('click', () => activate('learned', learnMessage));
$('l-keep').addEventListener('click', () => {
  asking = 0;
  showLearn(learn);
  learnMessage(true, t('„Eigene“ bleibt aktiv.'));
});

// ---------- ATtiny ----------
// The device programs the chip; the page starts it and shows the status.
let attiny = null;     // last status, null = no connection
let attinySet = 'own';  // set for the chip, follows the active set until the user chooses

// step -> [name, share of the progress bar in %]
const ATTINY_STEPS = {
  connect: ['Chip erkennen', 5], erase: ['Löschen|Chip', 2],
  flash: ['Firmware schreiben', 45], flashcheck: ['Firmware prüfen', 33],
  eeprom: ['Werte schreiben', 3], eepromcheck: ['Werte prüfen', 1],
  fuses: ['Fuses schreiben und prüfen', 1], test: ['Funktionstest', 10],
};

// error -> [big text, line below, value in it]
const ATTINY_ERRORS = {
  supply: () => ['Chip falsch herum?', 'Die Versorgung am Sockel bricht ein. Der Chip steckt falsch herum (Punkt = Pin 1, siehe Bild) oder es gibt einen Kurzschluss.'],
  nochip: () => ['Kein Chip gefunden', 'Der Chip antwortet nicht. Er fehlt, steckt falsch herum (Punkt = Pin 1, siehe Bild) oder hat keinen Kontakt.'],
  wrong: () => ['Falscher Chip', 'Kennung {0}. Es gehen nur ATtiny85 (1E 93 0B) und ATtiny45 (1E 92 06). Es wurde nichts geschrieben.', attiny.sig],
  verify: () => ['Prüfen fehlgeschlagen', 'Im Schritt „{0}“ kam etwas anderes zurück als geschrieben. Sitz des Chips und Leitungen prüfen, dann erneut bespielen. Den Chip so nicht einbauen.', t(ATTINY_STEPS[attiny.step][0])],
  outlow: () => ['Funktionstest nicht bestanden', 'Pin 3 (PB4) liegt schon vor dem Start auf Masse. Leitung zu GPIO16 auf Kurzschluss prüfen, dann erneut bespielen.'],
  outhigh: () => ['Funktionstest nicht bestanden', 'Der Chip meldet nicht dauerhaft „ausgelöst“. Leitung von Pin 3 (PB4) zu GPIO16 prüfen, dann erneut bespielen.'],
};

function attinyText() {
  const a = attiny;
  if (!a) return ['', '', '–', t('Keine Verbindung. Ein laufender Vorgang geht auf dem Gerät weiter.')];
  if (a.busy) return ['wait', a.chip, t(ATTINY_STEPS[a.step][0]) + ' …', t('Chip nicht herausnehmen')];
  if (a.err) {
    const [text, ...sub] = ATTINY_ERRORS[a.err]();
    return ['failed', a.chip, t(text), t(...sub)];
  }
  if (a.job === 'check') return ['done', '', t('{0} erkannt', a.chip), t('Kennung {0}. Es wurde nichts geschrieben.', a.sig)];
  if (a.job === 'program') {
    return ['done', '', t('{0} ist fertig', a.chip),
      t('Bespielt und geprüft mit „{0}“: {1}. Funktionstest bestanden: Ohne Sensor meldet der Chip „ausgelöst“. Er kann jetzt heraus.', t(SETS[a.set]), valuesText(a))];
  }
  return ['', '', t('ATtiny bespielen'), t('Chip wie im Bild einsetzen, dann „Bespielen“.')];
}

function showAttiny(m) {
  attiny = m;
  const [cls, step, text, sub] = attinyText();
  $('a-box').className = 'learn small ' + cls;
  setText('a-step', step); setText('a-text', text); setText('a-sub', sub);
  $('a-check').disabled = $('a-program').disabled = !m || m.busy;

  $('a-progress').hidden = !m || m.job !== 'program';
  if ($('a-progress').hidden) return;
  const names = Object.keys(ATTINY_STEPS), at = names.indexOf(m.step);
  const finished = !m.busy && !m.err;
  let sum = 0;
  const items = names.map((n, i) => {
    const [name, share] = ATTINY_STEPS[n];
    const done = finished || i < at;
    sum += done ? share : i === at ? share * m.pct / 100 : 0;
    const li = document.createElement('li');
    li.className = done ? 'ok' : i > at ? '' : m.err ? 'bad' : 'now';
    li.textContent = t(name);
    return li;
  });
  $('a-bar').value = sum;
  $('a-steps').replaceChildren(...items);
}

function showAttinyValues() {
  if (!cfg) return;
  showChoice('a-set', attinySet);
  for (const k in FIELDS) setText('a-' + k, `${cfg[attinySet][k]} ${FIELDS[k]}`);
  $('a-warn').hidden = !!cfg.learned;
}

$('a-set').addEventListener('change', ev => {
  attinySet = ev.target.value;
  showAttinyValues();
});

function showFirmware(m) {
  setText('a-ver', t(m.ver));
  setText('a-size', t('{0} Byte (ATtiny85), {1} Byte (ATtiny45)', m.t85, m.t45));
}

const attinyMessage = messageIn('a-msg');

$('a-check').addEventListener('click', () => post('/api/attiny/check', '', undefined, attinyMessage));
$('a-program').addEventListener('click', () => {
  if (!cfg) return;
  if (!cfg.learned &&
      !confirm(t('Es wurde noch nicht gelernt. Trotzdem mit der Schwelle {0} Pa bespielen?', cfg.own.thr))) return;
  post('/api/attiny/program', '', new URLSearchParams({ set: attinySet }), attinyMessage);
});

// ---------- Network ----------
let savedSsid = '';

function showInfo(m) {
  serialBox.checked = m.serial;
  savedSsid = m.saved;
  let text;
  if (m.net === 'AP') {
    text = t('Hotspot „{0}“ (offen), IP {1}', m.ssid, m.ip);
    if (m.saved) text += ' – ' + t('gespeichertes WLAN „{0}“ nicht erreichbar', m.saved);
  } else {
    text = t('WLAN „{0}“', m.ssid) + (m.rssi ? ` (${m.rssi} dBm)` : '') + `, IP ${m.ip}`;
  }
  document.getElementById('netinfo').textContent = text;
  document.getElementById('setup-link').hidden = m.net !== 'AP';
  document.getElementById('forget').hidden = !m.saved;
  document.getElementById('dropped').textContent =
    m.dropped ? t('Für die Anzeige verworfen: {0}', m.dropped) : '';
}

document.getElementById('forget').addEventListener('click', async () => {
  if (!confirm(t('WLAN „{0}“ vergessen? BaroBumper startet neu und öffnet den Hotspot „BaroBumper“.', savedSsid))) return;
  try {
    const r = await api('/api/forget', { method: 'POST' });
    if (!r.ok) throw new Error(r.status);
    document.getElementById('netinfo').textContent =
      t('WLAN gelöscht, Neustart … Danach mit dem WLAN „BaroBumper“ verbinden.');
  } catch (e) {
    alert(t('Fehler: {0}', e.message));
  }
});

// ---------- WebSocket ----------
const conn = document.getElementById('conn');
const serialBox = document.getElementById('serial');
let ws;

function connect() {
  ws = new WebSocket(`ws://${location.host}/ws`);
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => { conn.textContent = t('verbunden'); conn.className = 'conn on'; };
  ws.onclose = () => {
    conn.textContent = t('getrennt'); conn.className = 'conn off';
    showState('unknown', '–', t('Keine Verbindung, Zustand unbekannt'));
    deviceState = -1;
    learn = null;
    showTrial(null);
    showAttiny(null);
    setTimeout(connect, 1000);
  };
  ws.onmessage = ev => {
    if (typeof ev.data === 'string') {
      const m = JSON.parse(ev.data);
      if (m.t === 'info') showInfo(m);
      if (m.t === 'cfg') showCfg(m);
      if (m.t === 'learn') showLearn(m);
      if (m.t === 'trial') showTrial(m);
      if (m.t === 'fw') showFirmware(m);
      if (m.t === 'attiny') showAttiny(m);
      return;
    }
    const view = new DataView(ev.data);
    if (view.getUint8(0) !== 2) return;
    updateState(view);
    addSamples(view);
    if (shownStep === 2 || shownStep === 4) renderLearn();
  };
}
connect();

serialBox.addEventListener('change', () => {
  if (ws && ws.readyState === 1) ws.send('serial ' + (serialBox.checked ? '1' : '0'));
});
document.getElementById('pause').addEventListener('click', e => {
  frozen = frozen ? null : samples.slice();
  e.target.textContent = t(frozen ? 'Weiter' : 'Anhalten');
});

// ---------- Chart ----------
function niceStep(range, ticks) {
  const raw = range / ticks;
  const mag = Math.pow(10, Math.floor(Math.log10(raw)));
  const f = raw / mag;
  return (f < 1.5 ? 1 : f < 3 ? 2 : f < 7 ? 5 : 10) * mag;
}

// data: samples from tStart to tEnd
// levels: [{at: sample => Pa or 0 for a gap, color: css variable, label, below: label below the line}]
// marks: [{t: ms, label, color}] on the curve
function drawChart(canvas, data, tStart, tEnd, levels, marks, empty = t('Warte auf Daten …')) {
  const ctx = canvas.getContext('2d');
  const dpr = window.devicePixelRatio || 1;
  const w = canvas.clientWidth, h = canvas.clientHeight;
  if (canvas.width !== Math.round(w * dpr) || canvas.height !== Math.round(h * dpr)) {
    canvas.width = Math.round(w * dpr); canvas.height = Math.round(h * dpr);
  }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, h);

  const css = getComputedStyle(document.documentElement);
  const cLine = css.getPropertyValue('--line'), cMuted = css.getPropertyValue('--muted');
  const cAccent = css.getPropertyValue('--accent'), cFg = css.getPropertyValue('--fg');
  const L = 64, R = 12, T = 12, B = 26;
  const pw = w - L - R, ph = h - T - B;

  if (data.length < 2) {
    ctx.fillStyle = cMuted; ctx.font = '14px system-ui';
    ctx.fillText(empty, L + 10, T + 24);
    return;
  }

  let lo = Infinity, hi = -Infinity;
  for (const s of data) { if (s.p < lo) lo = s.p; if (s.p > hi) hi = s.p; }
  for (const l of levels) {  // levels always visible
    for (const s of data) {
      const v = l.at(s);
      if (!v) continue;
      if (v < lo) lo = v;
      if (v > hi) hi = v;
    }
  }
  // minimum span 20 Pa so sensor noise is not blown up, and room for the labels
  const mid = (lo + hi) / 2, half = Math.max((hi - lo) / 2 * ph / (ph - 2 * 18), 10);
  lo = mid - half; hi = mid + half;

  const range = tEnd - tStart;
  const x = t => L + (t - tStart) / range * pw;
  const y = p => T + (hi - p) / (hi - lo) * ph;

  // grid + labels
  ctx.font = '12px system-ui'; ctx.lineWidth = 1;
  ctx.strokeStyle = cLine; ctx.fillStyle = cMuted;
  const step = niceStep(hi - lo, 5);
  ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
  for (let v = Math.ceil(lo / step) * step; v <= hi; v += step) {
    const yy = Math.round(y(v)) + 0.5;
    ctx.beginPath(); ctx.moveTo(L, yy); ctx.lineTo(L + pw, yy); ctx.stroke();
    ctx.fillText(Math.round(v), L - 6, yy);
  }
  ctx.textAlign = 'center'; ctx.textBaseline = 'top';
  const tStep = niceStep(range / 1000, 5);
  for (let s = 0; s <= range / 1000; s += tStep) {
    const xx = Math.round(L + pw - s * 1000 / range * pw) + 0.5;
    ctx.beginPath(); ctx.moveTo(xx, T); ctx.lineTo(xx, T + ph); ctx.stroke();
    ctx.fillText(s === 0 ? '0 s' : `−${s} s`, xx, T + ph + 6);
  }

  // levels (dashed, with gaps)
  const last = data[data.length - 1];
  for (const l of levels) {
    ctx.strokeStyle = css.getPropertyValue(l.color);
    ctx.lineWidth = 1.5; ctx.setLineDash([6, 4]);
    ctx.beginPath();
    let open = false;
    for (const s of data) {
      const v = l.at(s);
      if (!v) { open = false; continue; }
      if (open) ctx.lineTo(x(s.t), y(v)); else ctx.moveTo(x(s.t), y(v));
      open = true;
    }
    ctx.stroke(); ctx.setLineDash([]);
  }

  // curve
  ctx.strokeStyle = cAccent; ctx.lineWidth = 1.5; ctx.lineJoin = 'round';
  ctx.beginPath();
  data.forEach((s, i) => (i ? ctx.lineTo(x(s.t), y(s.p)) : ctx.moveTo(x(s.t), y(s.p))));
  ctx.stroke();

  // names of the levels, readable on top of the curve
  ctx.textAlign = 'left'; ctx.lineWidth = 4; ctx.strokeStyle = css.getPropertyValue('--card');
  for (const l of levels) {
    if (!l.at(last)) continue;
    const yy = y(l.at(last)) + (l.below ? 4 : -3);
    ctx.fillStyle = css.getPropertyValue(l.color);
    ctx.textBaseline = l.below ? 'top' : 'bottom';
    ctx.strokeText(l.label, L + 6, yy);
    ctx.fillText(l.label, L + 6, yy);
  }

  // marks
  ctx.font = 'bold 13px system-ui'; ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
  for (const m of marks) {
    const s = data.find(d => d.t >= m.t);  // the exact sample may have been dropped for the display
    if (!s || m.t < data[0].t) continue;
    ctx.fillStyle = m.color ? css.getPropertyValue(m.color) : cFg;
    ctx.beginPath(); ctx.arc(x(s.t), y(s.p), 5, 0, 2 * Math.PI); ctx.fill();
    ctx.fillText(m.label, x(s.t), y(s.p) - 8);
  }
}

// Samples of the last ms milliseconds
function tail(all, ms) {
  if (!all.length) return all;
  const from = all[all.length - 1].t - ms;
  let i = all.length;
  while (i > 0 && all[i - 1].t >= from) i--;
  return all.slice(i);
}

const NO_SAMPLE = { t: 0, z: 0, h: 0 };

// Zero point and threshold as they were in use at each sample
const usedLevels = last => [
  { at: s => s.z, color: '--ok', label: t('Nullpunkt {0} Pa', last.z), below: true },
  { at: s => s.z && s.z + s.h, color: '--bad', label: t('Schwelle +{0} Pa', last.h) },
];

function drawLive() {
  const data = tail(frozen || samples, WINDOW_MS);
  const last = data[data.length - 1] || NO_SAMPLE;
  if (data.length > 1) {
    let lo = Infinity, hi = -Infinity;
    for (const s of data) { if (s.p < lo) lo = s.p; if (s.p > hi) hi = s.p; }
    $('span').textContent = hi - lo;
  }
  drawChart($('chart'), data, last.t - WINDOW_MS, last.t, usedLevels(last), []);
}

// Steps 2 and 4: the curve goes on while recording and during a trial
function drawLearnLive() {
  const data = tail(samples, LEARN_WINDOW_MS), last = data[data.length - 1] || NO_SAMPLE;
  const levels = [], marks = [];
  if (shownStep === 4) {
    // The threshold as shown by the slider, for the whole curve: that shows
    // at once which of the last presses would trigger.
    const v = Number(range.value);
    levels.push({ at: s => s.z, color: '--ok', label: t('Nullpunkt'), below: true });
    levels.push({ at: s => s.z && s.z + v, color: '--bad', label: t('Schwelle +{0} Pa', v) });
    for (const t of triggerTimes) marks.push({ t, label: '', color: '--bad' });
  } else {
    // While recording, peaks are measured from the zero point of the learning.
    const zero = learn.phase === 'rest' ? 0 : learn.zero;
    levels.push({ at: s => zero || s.z, color: '--ok', label: t('Nullpunkt'), below: true });
    learn.peaks.forEach((p, i) => { if (p[1] && i !== learn.slot) marks.push({ t: p[0], label: String(i + 1) }); });
    if (learn.phase === 'press') marks.push({ t: learn.cur[0], label: String(learn.slot + 1) });
  }
  drawChart($('l-live-chart'), data, last.t - LEARN_WINDOW_MS, last.t, levels, marks);
}

// Step 3: the presses as recorded
function drawLearn() {
  if (!learnView) return;
  const levels = [], marks = [];
  if (learn && learn.zero) {
    levels.push({ at: () => learn.zero, color: '--ok', label: t('Nullpunkt'), below: true });
    learn.peaks.forEach((p, i) => { if (p[1]) marks.push({ t: p[0], label: String(i + 1) }); });
    const v = learn.thr;
    if (v) levels.push({ at: () => learn.zero + v, color: '--bad', label: t('Neue Schwelle +{0} Pa', v) });
  }
  drawChart($('l-chart'), learnView.data, learnView.from, learnView.to, levels, marks, t('Keine Kurve aufgezeichnet'));
}

function draw() {
  requestAnimationFrame(draw);
  if ($('tab-live').classList.contains('active')) drawLive();
  if ($('l-curve').open && $('l-chart').offsetParent) drawLearn();
  if (learn && $('l-live').offsetParent) drawLearnLive();
}
requestAnimationFrame(draw);
