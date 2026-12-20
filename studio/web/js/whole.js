// whole.js — the page of a whole screen: a piece of development/ that is a firmware of its own (studio/screens.py) — opened
// from the start window's Development, in the editor's frame (20 Dec 2026, the user's pick: variant 3 of
// web/mockups/development-screens.html). The same cards and bar with other things in them (studio.css: body.whole — .e-only
// is the editor's, .w-only this page's): on the left its files (a click — in the person's code editor) and its log with a
// line for commands; in the middle the screen itself — its own code compiled for the browser, the mouse is a finger; on the
// right the board and Load, what it is, how big it is, what is on the board.
//
// A file saved — the screen renews by itself: studio.py is asked every second what is in the folder, and builds it anew (a
// few seconds). A mistake in it — the file, the line and why, in red; the last good one goes on. The editor and its project
// stay behind as they were, their engines at rest.
import { boardFor } from './screen.js';
import { Copy } from './engine.js';
import { on, emit } from './state.js';
import { initBoard, loadFor, boardMark, onBoard } from './board.js';
import { liveOff } from './live.js';
import { initSplit } from './panels.js';
import { pieceOf, pieceName, pieceAbout, troubleAt, onPieces, openFolder, openFile, copyPiece } from './pieces.js';
import { T, RU, ago, wayName } from './i18n.js';

const $ = (id) => document.getElementById(id);
const LINES = 400;  // (kept in the log)
// The page's own commands (engine/halo_web.cpp): not named in the hint — the screen's are
const OURS = new Set(['pause', 'resume', 'step', 'slow', 'bright', 'boot', 'pwr', 'shake', 'redraw', 'steps', 'help']);
const CODE = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M5.5 4.5 2 8l3.5 3.5M10.5 4.5 14 8l-3.5 3.5"/></svg>';
const FILE = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M4 2h5.5L12.5 5v9H4z"/><path d="M9.2 2v3.3h3.3"/></svg>';

// The open one: {id, b: its board's passport, way, v: the passport for that way up; files, size, ways — as studio.py says;
// js, run: the code on the screen now and its copy; stamp: of the folder it was built from; error, crash; z, fit: the view}
let now = null, gone = () => {};
export const wholeOpen = () => now;

export function openWhole(p, b, way = p.way) {
  if (now?.id === p.id && now.b.id === b.id) return;  // (its tile again: as it was)
  const w = now = { id: p.id, b, way: way || b.orientation || null, files: [], size: {}, ways: {}, js: '', run: null, stamp: '', error: p.error, crash: '',
    can: true, fresh: [], typed: [], names: [], z: 1, fit: true, missing: 0 };
  document.body.classList.add('whole');
  $('whole-box').hidden = false;
  $('whole-log').replaceChildren(), ($('whole-cmd').value = ''), ($('whole-cmd').placeholder = T('Command'));
  liveOff(), initBoard();
  loadFor({ id: w.id, board: b, name: () => pieceName(pieceOf(w.id) || p), get way() { return w.way; }, trouble: () => (w.error ? T(w.error) : ''),
    told: (kind, words) => { tell(w, T(words), kind === 'error' ? 'bad' : 'me'); } });
  if (p.error) tell(w, T(p.error), 'bad');
  sized(w), facts(w), marks(w), board(), look();
  if (!looping) looping = true, requestAnimationFrame(frame);
}

export function closeWhole() {
  if (!now) return;
  now = null;
  document.body.classList.remove('whole');
  $('whole-box').hidden = true;
  loadFor(null);
  emit('view');  // (the editor's zoom next to its buttons again)
}

// ---------- What studio.py says of it: asked every second ----------
const ask = (w, more = '') => fetch(`/api/screen?id=${w.id}&board=${w.b.id}${w.way ? `&way=${w.way}` : ''}${more}`, { cache: 'no-store' });

async function look() {
  const w = now;
  if (!w || w.looking || document.visibilityState !== 'visible') return;
  w.looking = true;
  try {
    const r = await ask(w, '&look=1');
    if (now !== w) return;
    if (r.status === 404 && ++w.missing > 3) return gone();  // (an editor may write a file by taking it away first)
    if (!r.ok) return;
    w.missing = 0;
    const j = await r.json();
    if (now !== w) return;
    take(w, j);
    if (j.stamp !== w.stamp && !w.building) build(w, j.stamp);
  } catch (e) { /* studio.py is not running: as it was */ } finally { w.looking = false; }
}

function take(w, j) {
  w.files = j.files, w.size = j.size, w.ways = j.ways, w.can = j.can, w.pageWay = j.page_way, w.opens = j.opens;
  if ((j.way || null) !== w.way) w.way = j.way || null, (w.run = null), (w.js = ''), sized(w);  // (another way up in its passport)
  facts(w), marks(w);
}

// Its code as it is now, built and started; the one before it goes on till then
async function build(w, stamp) {
  w.building = true, w.stamp = stamp;
  const slow = setTimeout(() => { if (now === w) note(w.run ? 'Building the new code…' : 'Preparing the preview…'); }, 300);  // (there already: not a word)
  try {
    const r = await ask(w), j = await r.json();
    if (now !== w) return;
    if (!r.ok) throw new Error(j.error || String(r.status));
    w.stamp = j.stamp;
    w.error = trouble(w, j.error);
    take(w, j);
    if (j.js && j.js !== w.js) await start(w, j.js);
  } catch (e) {
    if (now !== w) return;
    if (e instanceof TypeError) w.stamp = '';  // (no answer: studio.py is starting again — asked anew)
    else w.error = trouble(w, e.message), marks(w);
  } finally {
    clearTimeout(slow), (w.building = false);
    if (now === w) note(''), none(w);
  }
}
const trouble = (w, text) => { if (text && text !== w.error) tell(w, T(text), 'bad'); return text || ''; };

// ---------- Its code in the page ----------
async function start(w, js) {
  const run = new Copy($('whole-scr'), w.v.w, w.v.h), way = w.way;
  let ear = (s) => tell(w, s);
  const hear = (s) => ear(String(s));
  w.js = js, w.crash = '';
  try {
    const { default: make } = await import(js);
    const M = await make({ print: hear, printErr: hear });
    if (now !== w || w.js !== js || w.way !== way) return;
    run.begin(M), (run.first = true);
    const said = [];  // (the names of its commands: for the hint in the line)
    ear = (s) => said.push(s), run.command('help'), (ear = (s) => tell(w, s));
    w.names = said.join(' ').split(/\s+/).filter((n) => n && !OURS.has(n));
    w.run = run;
    hint(w), marks(w), none(w), picture(w, run);
  } catch (e) {
    if (now === w) stopped(w, e);
  }
}
// A trap in it (memory, a division…): its last picture stays, the arrow starts it again
function stopped(w, e) {
  console.error(e);
  if (w.run) w.run.dead = true;
  w.crash = String(e?.message || e).split('\n')[0].slice(0, 160);
  tell(w, T('It stopped: {0}', w.crash), 'bad');
  marks(w);
}
export function again() {
  const w = now;
  if (w?.js && !w.building) w.run = null, start(w, w.js);
}

let looping = false;
function frame(t) {
  if (!now) return void (looping = false);
  requestAnimationFrame(frame);
  const w = now, r = w.run;
  hearOut(w);
  if (!r || r.dead || $('start').classList.contains('on')) return;
  try {
    const was = r.next;
    r.frame(t);
    if (r.first && r.next !== was) r.first = false, r.paint(true), ($('whole-pic').hidden = true);
    const lit = !!r.M._web_display_on();
    if (lit !== r.lit) r.lit = lit, $('whole-scr').style.visibility = lit ? '' : 'hidden';  // (the display off: black)
  } catch (e) { stopped(w, e); }
}

// ---------- The screen: its size and shape, its place ----------
function sized(w) {
  const v = w.v = boardFor(w.b, w.way), dev = $('whole-dev'), cv = $('whole-scr'), pic = $('whole-pic'), p = pieceOf(w.id);
  cv.width = v.w, cv.height = v.h, (cv.style.visibility = '');
  dev.style.width = v.w + 'px', dev.style.height = v.h + 'px';
  dev.style.borderRadius = v.shape === 'round' ? '50%' : `${v.corner || 2}px`;
  pic.hidden = !p?.pictured;
  if (p?.pictured) pic.src = `/api/pieces/pic?id=${w.id}&v=${p.pictured}`;
  w.fit = true, place(w);
}
// Where the editor puts a screen it edits, as big (stage.js: editFitZoom, editCenter) — nothing jumps between the two
function place(w) {
  const { width, height } = $('whole-box').getBoundingClientRect(), { w: W, h: H } = w.v, dev = $('whole-dev');
  if (w.fit) w.z = Math.max(0.25, Math.min(2, Math.floor(Math.min((width - 600) / W, (height - 230) / H) * 4) / 4));
  const z = w.z, x = (width - W * z) / 2, y = (height - H * z) / 2 - 6, g = Math.max(8, 18 * z);
  dev.style.transform = `translate(${x}px, ${y}px) scale(${z})`;
  dev.classList.toggle('pixels', z >= 1.5);
  $('whole-name').style.top = `${y - 10 * z - 29}px`;
  $('whole-box').style.backgroundSize = `${g}px ${g}px`, $('whole-box').style.backgroundPosition = `${x}px ${y}px`;
  $('zoom-val').textContent = Math.round(z * 100) + '%';
}
export function zoomWhole(k) {
  now.fit = false, now.z = Math.max(0.1, Math.min(4, now.z * k)), place(now);
}
export function fitWhole() {
  now.fit = true, place(now);
}

// ---------- The log, the line for commands ----------
function tell(w, text, cls = '') {
  w.fresh.push([text, cls]);
}
function hearOut(w) {  // (once a frame, however much it says)
  if (!w.fresh.length) return;
  const box = $('whole-log'), down = box.scrollHeight - box.scrollTop - box.clientHeight < 30;
  box.append(...w.fresh.slice(-LINES).map(([textContent, className]) => Object.assign(document.createElement('p'), { textContent, className })));
  w.fresh = [];
  while (box.childElementCount > LINES) box.firstChild.remove();
  if (down) box.scrollTop = box.scrollHeight;
}
function hint(w) {
  $('whole-cmd').placeholder = T('Command: {0}', (w.names.length ? w.names.slice(0, 3) : ['help']).join(', '));
}
function command(w, line) {
  w.typed = [...w.typed.filter((s) => s !== line), line], w.back = 0;
  tell(w, '› ' + line, 'me');
  if (!w.run || w.run.dead) return tell(w, T('It is not running'), 'bad');
  try { w.run.command(line); } catch (e) { stopped(w, e); }
}

// ---------- The cards ----------
function facts(w) {
  const p = pieceOf(w.id);
  if (!p) return;
  const name = pieceName(p), about = pieceAbout(p), { bytes, share } = w.size;
  for (const id of ['proj-name', 'whole-name', 'whole-title']) if ($(id).textContent !== name) $(id).textContent = name;
  const text = T(about);
  if ($('whole-about').textContent !== text) $('whole-about').textContent = text;
  $('whole-about').parentElement.hidden = !about;
  $('whole-size').parentElement.hidden = !bytes;
  if (bytes) $('whole-size').textContent = `${T('{0} MB', (bytes / 1e6).toLocaleString(RU ? 'ru' : 'en', { minimumFractionDigits: 1, maximumFractionDigits: 1 }))} · ${share}${RU ? ' ' : ''}%`;
  $('whole-act').textContent = T(p.mine ? 'Open its folder' : 'Make my own copy');
  const ways = Object.entries(w.ways), key = JSON.stringify([ways, w.pageWay]);
  if (key === w.waysKey) return;
  w.waysKey = key;
  $('whole-ways').parentElement.hidden = ways.length < 2;
  $('whole-ways').replaceChildren(...ways.map(([k, label]) => Object.assign(document.createElement('button'),
    { textContent: wayName(label), className: k === w.pageWay ? 'on' : '', onclick: () => { if (k !== w.pageWay) w.way = k, w.run = null, w.js = w.stamp = '', sized(w), look(); } })));
}

// Its files, the one with a mistake red; the mistake itself at the bottom
function marks(w) {
  const at = w.error && troubleAt(w.error), mine = !!pieceOf(w.id)?.mine, words = w.error ? T(w.error) : w.crash ? T('It stopped: {0}', w.crash) : '';
  const bad = at && w.files.find((f) => f.name === at.file || f.name.endsWith('/' + at.file));
  w.bad = bad ? { ...at, file: bad.name } : null;
  const pill = $('whole-err');
  pill.hidden = !words, pill.disabled = !(w.bad && mine), pill.title = w.error;
  pill.lastElementChild.textContent = words;
  boardMark();
  const rows = w.files.map((f) => [f.name, f === bad && at.line ? T('line {0}', at.line) : ago(f.at), f === bad]), key = JSON.stringify([rows, mine]);
  if (key === w.filesKey) return;
  w.filesKey = key;
  $('whole-list').replaceChildren(...rows.map(([name, when, red]) => {
    const li = document.createElement('li');
    li.className = 'layer' + (red ? ' bad' : '') + (mine ? ' mine' : '');
    li.innerHTML = `<span class="layer-icon">${/\.(ino|h|hpp|inc|ipp|cpp|c|cc)$/i.test(name) ? CODE : FILE}</span><span class="layer-name" translate="no"></span><span class="when" translate="no"></span>`;
    li.children[1].textContent = li.title = name, li.children[2].textContent = when;
    if (mine) li.onclick = () => openFile(w.id, name, red ? at.line : 0);
    return li;
  }));
}

async function board() {
  const w = now, words = w && (await onBoard());
  if (w && now === w) $('whole-on').textContent = $('whole-on').title = words;
}
const note = (text) => { $('whole-note').textContent = T(text); };
// Nothing to build it with, nothing built before: its picture, and where it is alive
const none = (w) => { $('whole-none').hidden = w.can || !!w.js; };

// ---------- Its picture on the start window: what it shows a moment after it was built, when there is none or an older one ----------
// (the way up it opens in: its tile's shape)
function picture(w, run) {
  setTimeout(() => {
    const p = pieceOf(w.id), code = Math.max(0, ...w.files.filter((f) => !/\.md$/i.test(f.name)).map((f) => f.at));
    if (now !== w || w.run !== run || run.dead || run.first || w.error || w.pageWay !== w.opens || !p?.mine || p.pictured > code - 5) return;
    $('whole-scr').toBlob((png) => { if (png) fetch(`/api/thumb?piece=${w.id}`, { method: 'PUT', body: png }).catch(() => {}); }, 'image/png');
  }, 2500);
}

// lost — its folder is gone (deleted, renamed): back to the start window
export function initWhole(lost) {
  gone = lost;
  const dev = $('whole-dev'), box = $('whole-box'), cmd = $('whole-cmd');
  let held = false;
  const finger = (down, e) => {
    const r = dev.getBoundingClientRect(), w = now;
    if (!w?.run || w.run.dead) return;
    try {
      w.run.touch(down, ((e.clientX - r.left) / r.width) * w.v.w, ((e.clientY - r.top) / r.height) * w.v.h, e.timeStamp);
    } catch (err) { stopped(w, err); }
  };
  dev.addEventListener('pointerdown', (e) => {
    if (e.button !== 0) return;
    dev.setPointerCapture(e.pointerId);
    held = true, finger(true, e);
  });
  // (every move the browser gathered since the last frame, each with its own time: the finger's speed comes from them)
  dev.addEventListener('pointermove', (e) => {
    if (!held) return;
    const all = e.getCoalescedEvents ? e.getCoalescedEvents() : [];
    for (const ev of all.length ? all : [e]) finger(true, ev);
  });
  const lift = (e) => { if (held) held = false, finger(false, e); };
  dev.addEventListener('pointerup', lift), dev.addEventListener('pointercancel', lift);
  box.addEventListener('wheel', (e) => {
    e.preventDefault();
    if (now && (e.ctrlKey || e.metaKey)) zoomWhole(Math.exp(-e.deltaY * 0.01));
  }, { passive: false });
  new ResizeObserver(() => { if (now) place(now); }).observe(box);

  $('whole-again').onclick = again;
  if (RU) $('whole-clear').textContent = T('Clear the log');  // (not the word alone: "Clear" is the weather elsewhere)
  $('whole-clear').onclick = () => $('whole-log').replaceChildren();
  $('whole-err').onclick = () => { if (now?.bad) openFile(now.id, now.bad.file, now.bad.line); };
  $('whole-act').onclick = async () => {
    const w = now, p = pieceOf(w.id), act = $('whole-act');
    if (p.mine) return openFolder(w.id);
    act.disabled = true;
    try {
      const mine = pieceOf(await copyPiece(w.id, T`${pieceName(p)} — mine`));
      if (now === w) openWhole(mine, w.b, w.way);
    } catch (e) { tell(w, T`Not made: ${e.message}`, 'bad'); }
    act.disabled = false;
  };
  // Enter — the command; ↑ ↓ — the ones typed before
  cmd.onkeydown = (e) => {
    e.stopPropagation();
    const w = now, line = cmd.value.trim();
    if (e.key === 'Enter' && line) cmd.value = '', command(w, line);
    if (e.key === 'Escape') cmd.blur();
    if (e.key !== 'ArrowUp' && e.key !== 'ArrowDown') return;
    e.preventDefault();
    w.back = Math.max(0, Math.min(w.typed.length, (w.back || 0) + (e.key === 'ArrowUp' ? 1 : -1)));
    cmd.value = w.typed[w.typed.length - w.back] || '';
  };

  const files = $('whole-files');  // (as tall as its files, up to half of the card; dragged — as it was let go)
  initSplit(files, $('whole-split'), $('whole-logs'), 'popka.split.whole', () => files.firstElementChild.offsetHeight + $('whole-list').offsetHeight + 14);
  setInterval(look, 1000);
  addEventListener('focus', look);  // (back from the code editor: at once)
  on((what) => { if (what === 'board') board(); });
  onPieces(({ list }) => {
    if (!list || !now) return;
    facts(now), marks(now);
  });
}
