// board.js — which board, and Load: studio.py makes the PopkaWatch sketch from the project, compiles it and uploads
// it (tools/flash.sh). The right card's head: the board — its icon, its short name and a dot (a click — which board
// and port), and Load, which shows its own progress: it fills with blue from the left, a spinner and the percent; then
// green "Done" (back to "Load" in 4 s) or red "Failed" (the reason — its tip; a click — again). Its width never changes:
// "⚡ Load" and 8 px at each side (fixWidth); the other states sit in its middle.
//
// Who is on the port (6 Nov 2026, docs/board-detect.md step 1): studio.py asks each board that appears "hello" (hello.h)
// and remembers boards by their MAC. The dot: green — our firmware, made from this project; blue — ours, but another
// project (or made before hello); amber — other firmware (or none); gray — no board, or still asking. The model is
// picked by itself — what the board said, or what it was last time. A board with other firmware, seen for the first
// time, is offered a Load once — and again if it was ours and has other firmware again (under the head; popka.offered:
// MAC → when it was shown, against the board's "since" from studio.py).
//
// The board's check (step 2): the board menu's "Check the board" — esptool reads the chip, its memory, its flash and
// the firmware that boots (the board restarts for a few seconds; nothing is written): rows under the board and the
// port, kept with the board (the next time shown at once). A firmware not ours — "Save its firmware": a copy into
// studio/backups (only what it needs: ~11 KB/s over the S3's USB). The first Load onto other firmware can save it
// first (a box in its question). A Load that couldn't reach the board's loader — the BOOT help: hold BOOT, plug in.
//
// A whole screen of development/ on its page (whole.js: loadFor) — the same card, the same Load, of that screen: its
// board, only by the cable, and nothing of it is remembered in the project behind.
import { BOARD, WAY, screenIcon } from './screen.js';
import { state, emit, on, change, saveAndRemember, projectName } from './state.js';
import { T, RU } from './i18n.js';
import { pieceOf, pieceName } from './pieces.js';
import { openMemory } from './memory.js';

const $ = (id) => document.getElementById(id);
let ports = [], boards = [], all = [];  // (boards — the one a Load is for; all — every board there is)
let phase = 'idle', idleAt = 0;  // 'idle' | 'running' | 'done' | 'error'
let userPickedPort = '', lastPid = '';
const picked = new Set();  // the boards whose model was picked by itself once (the user may change it after)
// The boards offered a Load: MAC → when (seconds) — again once it was ours and has other firmware again (its "since")
const offered = (() => {
  try {
    const v = JSON.parse(localStorage.getItem('popka.offered')) || {};
    return Array.isArray(v) ? Object.fromEntries(v.map((m) => [m, 0])) : v;  // (before: a list of MACs)
  } catch { return {}; }
})();
let shown = '';

// What a Load is of: the open project (null) — or a whole screen: {id, name(), board: its board's passport, way, trouble():
// what is wrong in its code now, told(kind, words): how its Load went}
let thing = null;
const itsBoard = () => thing?.board || BOARD;
const itsName = () => (thing ? thing.name() : projectName());
export function loadFor(w) {
  thing = w, userPickedPort = '';
  closeAsk(), $('board-pop').hidden = true;
  if (w) ports = ports.filter((p) => !p.wifi);  // (by the cable only: studio.py)
  $('board-port').replaceChildren();
  fillModel(), showTurn(), mark(), refresh();
}
function fillModel() {
  const b = itsBoard(), model = $('board-model');
  if (model.value === b.id && model.options.length) return;
  boards = thing ? [b] : all.filter((q) => q.id === b.id);
  model.replaceChildren(...boards.map((q) => new Option(q.short || q.name, q.id)));
}
export const boardMark = () => mark();  // (its trouble came or went)

// A project's name by its id (studio.py: /api/projects), asked before a Load's question; not known — its id made readable
const names = new Map();
const pidName = (pid) => names.get(pid) || pid.replace(/-/g, ' ').replace(/^./, (c) => c.toUpperCase());
const screenName = (id) => (pieceOf(id) ? pieceName(pieceOf(id)) : pidName(id));  // (a whole screen of development/)
async function knowNames() {
  try { for (const q of (await (await fetch('/api/projects', { cache: 'no-store' })).json()).projects) names.set(q.id, q.name); } catch (e) { /* the id then */ }
}
const targetOf = () => (!thing && state.project?.target && typeof state.project.target === 'object' ? state.project.target : {});

function boundSummary(t) {
  const parts = [];
  if (t.label) parts.push(t.label);
  if (t.com) parts.push(t.com);
  if (t.ip) parts.push(t.ip);
  if (!parts.length && t.mac) parts.push(t.mac);
  return parts.join(' · ') || t.port || T('another board');
}

function rememberTarget(p) {
  if (!p || !state.project || thing) return;
  const prev = targetOf();
  const prevMac = (prev.mac || '').toUpperCase();
  const nextMac = (p.mac || '').toUpperCase();
  const sameDev = !prevMac || !nextMac || prevMac === nextMac;
  const next = {
    port: p.port || (sameDev ? prev.port : '') || '',
    mac: nextMac || prevMac || '',
    com: p.wifi ? (sameDev ? prev.com || '' : '') : (p.port || (sameDev ? prev.com || '' : '')),
    ip: p.wifi ? (p.ip || (sameDev ? prev.ip || '' : '')) : (sameDev ? prev.ip || '' : ''),
    label: p.label || p.name || (sameDev ? prev.label || '' : ''),  // (the board's name, as the port menu shows it)
  };
  if (prev.port === next.port && prev.mac === next.mac && prev.com === next.com && prev.ip === next.ip && prev.label === next.label) return;
  change((proj) => { proj.target = next; }, { history: false });
}

function pickBestPort(list, prevPort) {
  if (!list.length) return '';
  if (userPickedPort && list.some((p) => p.port === userPickedPort)) return userPickedPort;
  const t = targetOf();
  const tMac = (t.mac || '').toUpperCase();
  const byTarget = (t.port && list.find((p) => p.port === t.port))
    || (tMac && list.find((p) => (p.mac || '').toUpperCase() === tMac))
    || (t.ip && list.find((p) => p.ip && p.ip === t.ip))
    || (t.com && list.find((p) => !p.wifi && p.port === t.com && (!tMac || !p.mac || p.mac.toUpperCase() === tMac)));
  if (byTarget) return byTarget.port;
  const byProject = list.find((p) => p.state === 'ours' && isIt(p));
  if (byProject) return byProject.port;
  const byModel = list.find((p) => p.model === itsBoard().id);
  if (byModel) return byModel.port;
  if (prevPort && list.some((p) => p.port === prevPort)) return prevPort;
  return list[0].port;
}

function mismatchWarning(p) {
  if (!p) return '';
  const b = itsBoard();
  if (p.check && Array.isArray(p.check.fits) && !p.check.fits.includes(b.id)) {
    const fw = p.check.firmware?.project ? `, ${p.check.firmware.project}` : '';
    return T`${p.name} (${p.check.chip || T('unknown chip')}${fw}) doesn't fit ${b.short || b.name}. Load anyway?`;
  }
  const t = targetOf(), tMac = (t.mac || '').toUpperCase(), pMac = (p.mac || '').toUpperCase();
  if (tMac && pMac && tMac !== pMac) {
    return T`This project is bound to ${boundSummary(t)}, but ${p.name} is selected. Load onto ${p.name} anyway?`;
  }
  if (!tMac && (t.com || t.ip) && p.port !== t.port && p.port !== t.com && (!p.ip || p.ip !== t.ip)) {
    return T`This project is bound to ${boundSummary(t)}, but ${p.name} is selected. Load onto ${p.name} anyway?`;
  }
  if (p.state === 'ours' && p.project && !isIt(p)) {
    return T`${p.name} runs the project “${pidName(p.project)}”. Replace it with “${itsName()}”?`;
  }
  if (p.state === 'ours' && p.piece && !isIt(p)) {  // (a whole screen of development/)
    return T`${p.name} runs “${screenName(p.piece)}”. Replace it with “${itsName()}”?`;
  }
  if (p.state === 'other') {
    return T`${p.name} runs other firmware. Load “${itsName()}” onto it?`;
  }
  return '';
}

async function refresh() {
  try {
    const r = await (await fetch('/api/boards', { cache: 'no-store' })).json();
    const list = thing ? r.ports.filter((p) => !p.wifi) : r.ports;
    all = r.boards, fillModel();
    const sel = $('board-port'), was = sel.value;
    const names = list.map((p) => `${p.port}\t${p.name}`).join('\n');
    const best = pickBestPort(list, was);
    if (!sel.options.length || names !== ports.map((p) => `${p.port}\t${p.name}`).join('\n') || (best && sel.value !== best)) {
      sel.replaceChildren(...(list.length ? list.map((p) => new Option(p.name, p.port)) : [new Option('not connected', '')]));
      if (best && list.some((p) => p.port === best)) sel.value = best;
    }
    ports = list;
  } catch (e) {
    ports = [];
  }
  const p = current();
  if (p && p.state === 'ours' && p.project === state.pid && !targetOf().mac && !targetOf().port) rememberTarget(p);
  // the model by itself — once for each board (what it said, or what it was last time)
  const key = p && (p.mac || p.port);
  if (checked && p && checked.mac !== (p.mac || '').toUpperCase()) checked = null, saved = '';  // (another board)
  if (p?.model && !picked.has(key) && boards.some((b) => b.id === p.model)) picked.add(key), ($('board-model').value = p.model);
  mark();
  // The quick settings panel edited on the watch (shade_watch.h: qsedit) — this project's watch: take it into the project?
  if (!thing && p?.qsedit && p.project === state.pid && !qsAsked.has(key)) {
    qsAsked.add(key);
    ask($('board-btn').closest('.card-head'), 'The quick settings panel was changed on the watch. Take it into the project?', 'Take', () => qsPull('take', p.port),
      { no: 'Keep mine', onNo: () => qsPull('forget', p.port) });
  }
}
const qsAsked = new Set();
async function qsPull(act, port) {
  const r = await fetch('/api/shade/pull', { method: 'POST', body: JSON.stringify({ act, port }) }).then((x) => x.json()).catch(() => ({}));
  if (act === 'take' && r.lines?.length) window.dispatchEvent(new CustomEvent('qs-pulled', { detail: r.lines }));
}

const current = () => ports.find((p) => p.port === $('board-port').value) || ports[0] || null;
// The board button's icon: the board (USB) or the waves (Wi-Fi)
const CHIP = '<svg viewBox="0 0 16 16" aria-hidden="true"><circle cx="8" cy="8" r="4.2"/><path d="M5.6 4.7 6.2 1.6h3.6l.6 3.1M5.6 11.3l.6 3.1h3.6l.6-3.1"/></svg>';
const WAVES = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M1.6 6.2a9.2 9.2 0 0 1 12.8 0M3.7 8.4a6.2 6.2 0 0 1 8.6 0M5.8 10.6a3.2 3.2 0 0 1 4.4 0"/><circle cx="8" cy="12.9" r=".6"/></svg>';

// Is it what a Load would put there?
const isProject = (p) => !!p.project && p.project === state.pid;
const isIt = (p) => (thing ? p.piece === thing.id : isProject(p));

// What is on the board, for Live and the dot: none | wait | ours (this project) | project (ours, another one or made
// before hello) | other. For a whole screen's page (is = isIt) — ours: that very screen
export function boardState(is = isProject) {
  const p = current();
  if (!p) return { state: 'none' };
  if (p.state === undefined) return { state: 'legacy', port: p.port };  // (an older studio.py: it doesn't ask — as before)
  const s = p.state === 'ours' ? (is(p) ? 'ours' : 'project')
    : p.state === 'old' ? 'project' : p.state === 'other' ? 'other' : 'wait';
  return { state: s, port: p.port, mac: p.mac, project: p.project || '', piece: p.piece || '', fw: p.fw || '', loaded: p.loaded || '' };
}

// The same in a word or two, for a whole screen's page: its row "On the board"
export async function onBoard() {
  const st = boardState(isIt);
  if (st.state === 'project' && st.project && !names.has(st.project)) await knowNames();
  return { none: T('not connected'), wait: T('checking…'), ours: T('this screen'), other: T('other firmware'), legacy: T('connected'),
    project: st.piece ? screenName(st.piece) : st.project ? pidName(st.project) : T('another project') }[st.state];
}

// "2026-11-06T12:03" → "6 Nov 12:03"
function when(t) {
  const d = t && new Date(t);
  return d && !isNaN(d) ? `${d.getDate()} ${d.toLocaleString(RU ? 'ru' : 'en', { month: 'short' })} ${d.toTimeString().slice(0, 5)}` : '';
}

// The tips, the dot; Load — enabled when there is a board and nothing runs
function mark() {
  const b = boards.find((q) => q.id === $('board-model').value), port = $('board-port').selectedOptions[0]?.text;
  const st = boardState(isIt), since = st.loaded ? T`, loaded ${when(st.loaded)}` : '';
  const there = st.project || (st.piece && screenName(st.piece));
  const what = {
    none: T('not connected'), wait: T('checking what is on it…'),
    ours: (thing ? T`PopkaStudio ${st.fw} · this screen` : T`PopkaStudio ${st.fw} · this project`) + since,
    project: !there ? T('PopkaStudio, an older firmware') : thing ? `PopkaStudio ${st.fw} · ${there}${since}`
      : T`PopkaStudio ${st.fw} · ${there}${since} — Load this one for Live`,
    other: thing ? T('other firmware') : T('other firmware — Load PopkaStudio onto it to use Live'),
    legacy: T('connected'),
  }[st.state];
  $('board-btn').title = (b ? b.name : T('Board')) + (ports.length ? ` · ${port} · ${what}` : ' · ' + T('not connected'));
  $('board-name').textContent = b ? b.short || b.name : 'Board';
  const btn = $('board-btn'), p = current();
  // Over Wi-Fi (web/mockups/ota206.html 1A): the waves instead of the board's icon; asleep — the gray dot, Load still on
  const air = !!p?.wifi, icon = btn.querySelector('svg');
  if (icon.dataset.air !== String(air)) icon.outerHTML = air ? WAVES : CHIP;
  btn.querySelector('svg').dataset.air = String(air);
  if (air && !p.awake) btn.title = BOARD.shape === 'round' ? T`${b ? b.name : 'Board'} · Wi-Fi · not listening — charge it, or Load and it waits`
    : T`${b ? b.name : 'Board'} · Wi-Fi · not listening — charge it or turn Studio on, or Load and it waits`;
  const nap = air && !p.awake;  // (a watch asleep: the gray dot)
  btn.classList.toggle('on', st.state !== 'none' && !nap);
  for (const k of ['ours', 'project', 'other', 'wait']) btn.classList.toggle('st-' + k, st.state === k && !nap);
  const now = `${st.state}|${st.project}|${st.piece}|${st.port}`;
  if (now !== shown) shown = now, emit('board');  // (Live: locked or not)
  if (st.state === 'other' && st.mac && (offered[st.mac] ?? -1) < (current()?.since || 0) && phase !== 'running') offer(st.mac);
  if (phase === 'running') return;
  $('flash').disabled = !ports.length || itsBoard().load === false;
  const trouble = thing?.trouble() || '';  // (a mistake in its code: pale — a click says which, and loads anyway if asked to)
  $('flash').classList.toggle('held', !!trouble);
  if (phase === 'idle') {
    $('flash').title = !ports.length ? 'Connect the board by USB' : trouble || (thing ? 'Load this screen onto the board'
      : air ? 'Load over Wi-Fi' : 'Load the watch onto the board');
  }
}

// A small question under its button: a line and two buttons (Live's too: live.js)
// (no — the other button's word, onNo — what it does besides closing; yes '' — that button alone)
export function ask(where, text, yes, onYes, { box = '', pic = '', no = 'Not now', onNo = null } = {}) {
  closeAsk();
  const pop = document.createElement('div');
  pop.className = 'ask-pop';
  pop.innerHTML = `${pic}<p></p>${box ? '<label class="ask-box"><input type="checkbox"><span></span></label>' : ''}
    <div class="ask-btns"><button class="ghost"></button>${yes ? '<button class="primary"></button>' : ''}</div>`;
  pop.querySelector('p').textContent = text;
  if (box) pop.querySelector('.ask-box span').textContent = box;
  pop.querySelector('.ghost').textContent = no;
  pop.querySelector('.ghost').onclick = () => { closeAsk(); onNo?.(); };
  if (!yes) return where.append(pop), pop;
  pop.querySelector('.primary').textContent = yes;
  pop.querySelector('.primary').onclick = () => {
    const checked = !!pop.querySelector('.ask-box input')?.checked;
    closeAsk();
    onYes(checked);
  };
  where.append(pop);
  return pop;
}
export function closeAsk() {
  for (const p of document.querySelectorAll('.ask-pop')) p.remove();
}

// A new board with other firmware: once — Load PopkaStudio onto it?
function offer(mac) {
  // (not now — Try, the start window, another question open: asked at the next look, kept only once it was shown)
  if (thing || document.body.dataset.mode === 'try' || document.querySelector('.start.on, .ask-pop')) return;
  offered[mac] = Math.floor(Date.now() / 1000);
  localStorage.setItem('popka.offered', JSON.stringify(offered));
  ask($('board-btn').closest('.card-head'), 'This board runs other firmware. Load PopkaStudio onto it — then Live works too.', 'Load',
    loadOrSave, { box: 'Save its firmware first' });
}

// The board's two buttons, its BOOT lit: the help when a Load or the check couldn't reach the board's loader
const BOOT_PIC = `<svg class="boot-pic" viewBox="0 0 240 92" aria-hidden="true">
  <circle cx="58" cy="46" r="38" fill="#000" stroke="#3b3c42" stroke-width="5"/>
  <rect x="94" y="24" width="9" height="15" rx="3" fill="#3b3c42"/><text x="112" y="36" class="dim">PWR</text>
  <rect x="94" y="52" width="9" height="15" rx="3" fill="#4c8dff"/><text x="112" y="64" class="on">BOOT — hold</text>
  <path d="M58 84v8" stroke="#6c6d74" stroke-width="4" stroke-linecap="round"/></svg>`;
function bootHelp() {
  ask($('board-btn').closest('.card-head'), 'The board didn\'t switch to flashing. Hold BOOT, unplug the cable and plug it back in, ' +
    'let go of BOOT — then Load again.', 'Load again', () => loadNow(), { pic: BOOT_PIC });
}

// One width for good: idle's "⚡ Load" and 8 px at each side (measured once the font is in)
function fixWidth() {
  if (phase === 'idle') $('flash').style.width = Math.round($('load-in').getBoundingClientRect().width) + 16 + 'px';
}

// idle — the bolt, "Load"; running — the fill, the spinner, the percent; done — "Done"; error — "Failed"
function show(kind, progress = 0, tip = '') {
  phase = kind;
  const btn = $('flash');
  btn.className = 'sq-btn ' + kind;
  $('load-txt').textContent = { idle: T('Load'), running: `${Math.round(progress)}%`, done: T('Done'), error: T('Failed') }[kind];
  $('load-fill').style.width = progress + '%';
  btn.title = tip;
  mark();
}

// Load: the project, and who it is (its id and revision: the board's hello says them after) — or the whole screen.
// asked — its mistake was shown already: Load anyway (the page may lack what the board has)
export async function loadNow(confirmed = false, asked = false) {
  if (phase === 'running' || !ports.length) return;
  const p = current(), it = thing;
  if (!confirmed) {
    if (!asked && it?.trouble()) return void ask($('board-btn').closest('.card-head'), it.trouble(), 'Load anyway', () => loadNow(false, true));
    if (p?.state === 'ours' && p.project && !isIt(p)) await knowNames();
    const warn = mismatchWarning(p);
    if (warn) {
      ask($('board-btn').closest('.card-head'), warn, 'Load anyway', () => loadNow(true));
      return;
    }
  }
  userPickedPort = p.port;
  rememberTarget(p);
  clearTimeout(idleAt);
  show('running', 0, 'Starting');
  const pid = state.pid;
  const port = $('board-port').value;
  const r = await fetch('/api/flash', {
    method: 'POST', body: JSON.stringify(it ? { piece: it.id, board: it.board.id, way: it.way, port }
      : { project: state.project, port, pid: state.pid, rev: state.rev }),
  }).catch(() => null);
  if (!r || !r.ok) {
    const e = r ? await r.json().catch(() => ({})) : {};
    it?.told('error', e.error || 'Could not start');
    return finish('error', e.error || 'Could not start');
  }
  follow((j) => {
    if (j.state === 'done' && !it && pid === state.pid) rememberTarget(ports.find((x) => x.port === p.port) || p);
    const words = j.step.replace(/^Failed: /, '');
    it?.told(j.state, words);
    finish(j.state, words, j.hint);
  });
}

// The job on the board (a Load or a copy) followed: its progress in the Load button, then done(job)
function follow(done) {
  let from = 0;
  const poll = async () => {
    let j;
    try {
      j = await (await fetch(`/api/job?from=${from}`, { cache: 'no-store' })).json();
    } catch (e) {
      return finish('error', 'PopkaStudio is not running');
    }
    from = j.lines;
    asleep(j.state === 'running' && j.hint === 'asleep');
    if (j.state === 'running') return show('running', j.progress, j.step), setTimeout(poll, 400);
    done(j);
  };
  poll();
}

// A Load over Wi-Fi to a watch not listening (web/mockups/ota206.html 3A; on battery it listens only in Studio — ota.h):
// it is built, and waits — ask to charge it or turn Studio on (the round 1.75C's shade has no Studio: to charge it)
let asking = null;
function asleep(on) {
  if (on && !asking?.isConnected) {  // (closed by a click elsewhere: back again — its Cancel is the only one)
    asking = ask($('board-btn').closest('.card-head'), BOARD.shape === 'round' ? 'The watch isn\'t listening. Put it on charge — the Load goes on by itself.'
      : 'The watch isn\'t listening. Put it on charge or turn on Studio in its shade — the Load goes on by itself.', '', null,
      { no: 'Cancel', onNo: () => fetch('/api/flash/cancel', { method: 'POST', body: '{}' }) });
  } else if (!on && asking) {
    asking.remove(), asking = null;
  }
}

function finish(kind, tip, hint = '') {
  show(kind, 100, tip);
  if (kind === 'done') idleAt = setTimeout(() => show('idle'), 4000);
  emit(kind === 'done' ? 'loaded' : hint === 'boot' ? 'load-stuck' : 'load-failed');  // (stuck: Load again comes — Live waits for it)
  if (hint === 'boot') bootHelp();
}

// A copy of the firmware on the board (backups/): its progress in the Load button; then (Load) — a Load
async function saveFirmware(thenLoad = false) {
  if (phase === 'running' || !ports.length) return;
  clearTimeout(idleAt);
  show('running', 0, 'Saving the firmware on the board');
  const r = await fetch('/api/backup', { method: 'POST', body: JSON.stringify({ port: $('board-port').value }) }).catch(() => null);
  if (!r || !r.ok) return finish('error', 'Could not save its firmware');
  follow((j) => {
    if (j.state !== 'done') return finish('error', j.step.replace(/^Failed: /, ''), j.hint);
    saved = j.result;
    showCheck();
    if (thenLoad) phase = 'idle', loadNow();
    else finish('done', T`Saved in ${j.result}`);
  });
}
// The Load the first one asks for: its firmware saved first, or not
export function loadOrSave(save) {
  return save ? saveFirmware(true) : loadNow(true);
}

// ---------- The board's check: its rows in the board menu ----------
let checking = false, checked = null, saved = '';
const MB = (n) => T`${n} MB`;
function showCheck() {
  const box = $('check-rows'), p = current(), c = checked || p?.check;
  $('check-btn').disabled = $('mem-btn').disabled = checking || !p || phase === 'running';
  $('mem-btn').hidden = checking;  // (its words take the line)
  $('check-btn').textContent = checking ? 'Checking… the board restarts' : 'Check the board';
  const t = targetOf();
  const bound = (t.com || t.ip || t.mac) ? boundSummary(t) : '';  // (a whole screen has none)
  if (!c) {
    if (!bound) return box.replaceChildren();
    const r = document.createElement('div');
    r.className = 'check-row';
    r.innerHTML = '<span>Bound</span><span></span>';
    r.lastChild.textContent = bound;
    return box.replaceChildren(r);
  }
  const st = boardState().state, fw = c.firmware;
  const what = st === 'ours' || st === 'project' ? 'PopkaStudio' + (p?.fw ? ` ${p.fw}` : '')
    : c.empty ? T('none') : fw ? [fw.family === 'Arduino' ? T('An Arduino sketch') : fw.project || T('Unnamed'), fw.version && fw.family !== 'Arduino' ? fw.version : '',
      fw.idf ? `(IDF ${fw.idf.replace(/^v/, '').split('-')[0]})` : ''].filter(Boolean).join(' ') : T('unknown');
  const fits = (c.fits || []).map((id) => boards.find((b) => b.id === id)?.short).filter(Boolean);
  const rows = [['Chip', `${c.chip}${c.rev ? ` · ${c.rev}` : ''}`], ['Memory', T`PSRAM ${c.psram ? MB(c.psram) : '—'} · flash ${MB(c.flash)}`],
    ['Firmware', what], ['Fits', fits.length ? fits.join(', ') : T('none of these boards')]];
  if (bound) rows.push(['Bound', bound]);
  if (saved) rows.push(['Saved', saved]);
  box.replaceChildren(...rows.map(([k, v]) => {
    const r = document.createElement('div');
    r.className = 'check-row';
    r.innerHTML = '<span></span><span></span>';
    r.firstChild.textContent = k, r.lastChild.textContent = v;
    return r;
  }));
  if (st === 'other' && !c.empty && !saved) {  // (not ours: a copy of it can be kept)
    const b = document.createElement('button');
    b.className = 'ghost small save-fw';
    const est = c.copy ? ` · ${T`${(c.copy.bytes / 1048576).toFixed(1)} MB`}, ~${c.copy.seconds < 90 ? T`${c.copy.seconds} s` : T`${Math.round(c.copy.seconds / 60)} min`}` : '';
    b.textContent = T('Save its firmware') + est;  // (how much and how long: ~40 KB/s)
    b.disabled = phase === 'running';
    b.onclick = () => { $('board-pop').hidden = true; saveFirmware(false); };
    box.append(b);
  }
}
async function check() {
  if (checking || phase === 'running') return;
  checking = true, showCheck();
  try {
    const r = await fetch('/api/check', { method: 'POST', body: JSON.stringify({ port: $('board-port').value }) });
    const j = await r.json();
    if (r.ok) checked = j;
    else if (j.hint === 'boot') $('board-pop').hidden = true, bootHelp();
    else $('check-btn').title = j.error || 'Could not check it';
  } catch (e) { /* studio.py is gone */ }
  checking = false, showCheck();
}

// A popover under its icon: one open at a time; a click anywhere else or Esc closes it
function toggle(pop) {
  const open = pop.hidden;
  for (const p of document.querySelectorAll('.hdr-pop')) p.hidden = true;
  pop.hidden = !open;
}

// A PopkaWatch project (2 Dec 2026: the 2.06 worn as a watch): its screen turned 180° — the way up it was made in
// (Vertical, Horizontal: the passport's "popkawatch" ways) and the one that way is "turned" to swap. The page serves one
// way up: the project saved with the other one, then the page reloaded for it (as for another board's project). The
// watch gets it with the next Load
function turnedWay() {
  const ways = BOARD.popkawatch?.ways;
  if (!ways || state.project?.kind !== 'popkawatch') return null;
  for (const [made, w] of Object.entries(ways)) {
    if (WAY === made) return w.turned;
    if (WAY === w.turned) return made;
  }
  return null;
}
function showTurn() {
  const to = thing ? null : turnedWay();
  $('turn-row').hidden = !to;
  const turned = !!to && !BOARD.popkawatch.ways[WAY];  // (now the turned one)
  for (const b of $('turn-seg').children) b.classList.toggle('on', (b.dataset.turned === '1') === turned);
}
async function turn() {
  const to = turnedWay();
  if (!to || phase === 'running') return;
  change((p) => { p.orientation = to; }, { history: false });
  if (!(await saveAndRemember(state.pid))) return;
  try { sessionStorage.setItem('popka.opening', 'open'); } catch (e) { /* the start window then */ }
  location.reload();
}

let ready = false;
export function initBoard() {
  lastPid = state.pid;
  showTurn();
  if (ready) return;  // (a whole screen's page opened before the editor was built: whole.js)
  ready = true;
  for (const b of $('turn-seg').children) b.onclick = () => (b.classList.contains('on') ? null : turn());
  on((what) => {
    if (what === 'project') {
      showTurn();
      if (state.pid !== lastPid) {
        lastPid = state.pid;
        userPickedPort = '';
        const best = pickBestPort(ports, '');
        if (best && ports.some((p) => p.port === best)) $('board-port').value = best;
        mark();
        if (!$('board-pop').hidden) showCheck();
      }
    }
  });
  if (BOARD.shape !== 'round') $('board-btn').querySelector('svg').innerHTML = screenIcon();  // (the screen's own shape)
  $('flash').onclick = () => (phase !== 'running' ? loadNow() : null);
  $('board-btn').onclick = () => { toggle($('board-pop')); showCheck(); };
  $('check-btn').onclick = check;
  $('mem-btn').onclick = () => { $('board-pop').hidden = true; openMemory($('board-port').value); };
  $('board-model').onchange = () => { mark(); showCheck(); };
  $('board-port').onchange = () => {
    userPickedPort = $('board-port').value;
    const p = current();
    if (p && p.state !== 'other') rememberTarget(p);
    mark();
    showCheck();
  };
  document.addEventListener('pointerdown', (e) => {
    if (!e.target.closest('.hdr-pick')) $('board-pop').hidden = true;
    if (!e.target.closest('.ask-pop, #live-box')) closeAsk();
  });
  document.addEventListener('keydown', (e) => { if (e.key === 'Escape') $('board-pop').hidden = true, closeAsk(); });
  show('idle');
  document.fonts.ready.then(fixWidth);
  refresh();
  setInterval(refresh, 2500);
}
