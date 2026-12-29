// main.js — PopkaStudio's page: the project, the map of screens drawn by the board's code, the panels around it.
import {
  fromYoutube, state, on, load, screens, home, selected, select, change, doUndo, doRedo, canUndo, canRedo, resetToDefault, emit,
  sync as saved, activeScreen, layerById, screenOf, KINDS, LISTED, listed, moveInList, refreshWeather, sortApart, stuck,
} from './state.js';
import { engines, runAll, renewCode } from './engine.js';
import { onPieces, engineAsked } from './pieces.js';
import { newCode } from './previews.js';
import { SHADE_OWN, shadeItems, ownItems } from './shade.js';
import { Stage } from './stage.js';
import { renderPalette, renderFunctions, refreshShelf, initSplit, renderScreens, renderLayers, renderProps, remove, duplicate, addScreen, toGallery, dropFace } from './panels.js';
import { initBoard } from './board.js';
import { initLive } from './live.js';
import { initStart, startOpen, thumbSoon, openingFailed } from './start.js';
import { wholeOpen, zoomWhole, fitWhole } from './whole.js';
import { initAbout } from './about.js';
import { initUpdate } from './update.js';
import { initMemory } from './memory.js';
import { initI18n, T } from './i18n.js';

window.popkaUp = true;  // (every script is in: index.html looks for it)
const $ = (id) => document.getElementById(id);
let stage;

async function start() {
  // The start window first, over the editor being built behind it; a project picked there — open, the view fitted
  let built;
  const ready = new Promise((r) => { built = r; });
  if (!/Mac|iPhone|iPad/.test(navigator.platform)) {  // (Windows, Linux: Ctrl, not ⌘, in the buttons' hints)
    for (const id of ['undo', 'redo']) $(id).title = $(id).title.replace('⇧⌘', 'Ctrl+Shift+').replace('⌘', 'Ctrl+');
  }
  initI18n();  // (the language: Russian — the page's texts as they appear)
  // (the options' words change width — the language, Live's switch: the plate follows)
  const ro = new ResizeObserver(() => state.mode && markMode());
  $('mode-slide').querySelectorAll('.slide-opt').forEach((b) => ro.observe(b));
  initAbout();
  initUpdate();  // (a newer PopkaStudio: the number on the heart)
  initMemory();  // (device memory window: live SRAM/PSRAM/flash and the project's screens)
  initStart((fresh, other) => {
    if (state.mode === 'try' || (fresh && state.mode !== 'edit')) setMode('edit');  // (a new project: in Edit)
    if (fresh || other) {
      stage.mapView = null;
      stage.fit();
    }
    thumbSoon(stage, 2500);
  }, ready);
  await load();
  stage = new Stage();
  stage.onEdit = () => setMode('edit');
  stage.onGallery = (kind) => toGallery(stage, kind);  // (a card dropped on a screen that is no gallery)
  stage.onFace = (key, s) => dropFace(stage, key, s);  // (a whole watch face dropped on a screen)
  await stage.start();
  stage.live.onAssets = () => stage.live.sync(screens());
  on((what) => {
    if (what === 'project') ytCopy(), stage.sync(), renderFunctions(), renderProps(stage), history(), refreshWeather();
    if (what === 'weather') stage.sync();  // (the cities' numbers came)
    if (what === 'structure') renderScreens(stage), renderLayers(), renderProps(stage, true), refreshShelf();
    if (what === 'select' && screens().some((s) => s.layers.some((l) => l.type === 'mpart'))) stage.sync();  // (the map's part picked: engine.js mps)
    if (what === 'select') renderFunctions(), renderScreens(stage), renderLayers(), renderProps(stage), stage.reveal(), stage.ensureTiles();  // (the page picked: its frame, its row)
    if (what === 'screen') stage.screenChanged(), stage.ensureTiles(), renderScreens(stage), renderLayers(), state.mode === 'edit' && stage.focus(activeScreen());
    if (what === 'view' && !wholeOpen()) $('zoom-val').textContent = Math.round(stage.zoom() * 100) + '%';
  });
  stage.sync();
  markMode();
  emit('view');  // the zoom kept from the last time — next to its buttons
  renderPalette(stage);
  ytCopy();
  initSplit();
  renderScreens(stage);
  renderLayers();
  renderProps(stage, true);
  history();
  initBoard();
  initLive(() => setMode('edit'));
  document.fonts.ready.then(markMode);  // (the words' widths with the page's font)
  runAll(() => stage.drawOverlay(), () => stage.showEngines());
  onPieces(({ list, code }) => {
    if (list) sortApart(), redraw();
    if (code) renew();
  });
  status();
  setInterval(status, 400);
  refreshWeather();
  setInterval(refreshWeather, 60000);  // (asks again only every 10 minutes, or when the cities change)
  built();
}

// A copy from the YouTube tab: no + New screen, no Reset (studio.css: body.yt-copy); its palette — the ready project's kit
let ytPid = null;
function ytCopy() {
  document.body.classList.toggle('yt-copy', fromYoutube());
  if (ytPid !== null && ytPid !== state.pid && stage) renderPalette(stage);  // (another project opened: its own palette)
  ytPid = state.pid;
}

// The pieces of development/ (pieces.js): their list or fields changed — all that shows them, anew; their code — the engine
// with it (~20 s: studio.py builds it, the old one goes on till then), the words in the corner; Try — on the same screen
function redraw() {
  if (!state.pid) return;
  emit('project'), emit('structure');
}
let renewing = false;
async function renew() {
  if (renewing) return;
  renewing = true, engineAsked();
  noteUntil = Infinity, $('status').textContent = T('Building the new code…');
  try {
    const open = state.mode === 'try' && stage.tryScreen();
    await renewCode();
    newCode();
    if (open && state.mode === 'try') stage.live.command('wake'), stage.live.skip(700), stage.tryGo(open);
  } catch (e) { console.error(e); }
  renewing = false, noteUntil = 0;
  redraw();
}

function history() {
  $('undo').disabled = !canUndo();
  $('redo').disabled = !canRedo();
}

let noteUntil = 0;

// The corner at the bottom right: only a short note after something was done (4 s) — no standing line (the mode, the
// screen, how many layers: the user didn't need it, 5 Nov 2026)
function status() {
  if (saved.note) noteUntil = performance.now() + 4000, ($('status').textContent = saved.note), (saved.note = '');
  if (state.mode === 'try') stage.tryName();
  if (performance.now() >= noteUntil && $('status').textContent) $('status').textContent = '';
}

// ---------- Toolbar ----------
// The mode — one slider with three places: Edit (one screen and its layers), Try (the whole watch as on the board, at
// the same place), Map (all screens and the links)
function markMode() {
  const m = state.mode;
  $('mode-slide').className = 'slide e-only at-' + m;
  for (const b of $('mode-slide').querySelectorAll('.slide-opt')) b.setAttribute('aria-checked', String(b.dataset.mode === m));
  // The plate under the one that is on: the options are as wide as their words (Edit has the Live switch in it)
  const on = $('mode-slide').querySelector(`[data-mode="${m}"]`), plate = $('mode-slide').querySelector('.slide-thumb');
  plate.style.setProperty('--x', on.offsetLeft + 'px'), plate.style.setProperty('--w', on.offsetWidth + 'px');
  $('try').hidden = m !== 'try';
  document.body.dataset.mode = m;  // (Try: the cards only their heads)
}

function setMode(m) {
  if (m === state.mode) return;
  if (m === 'try') {
    stage.leaveMap();  // (from Map: the picked screen fitted; Map's view kept)
    stage.lastMode = state.mode;
    state.mode = 'try';
    stage.live.show(true);  // (seen from now: the project first, then the commands below)
    stage.live.sync(screens());
    // Start awake (it went to Always On by itself behind Edit; a lock stays) on the screen being edited, reached as on
    // the board (nothing opens it — the face)
    stage.live.command('wake'), stage.live.skip(700);
    const s = activeScreen();
    stage.inView(s);
    if (!stage.tryGo(s)) saved.note = T`Nothing opens ${s.name} yet — Try starts on ${home().name}`;
  } else {
    if (state.mode === 'try') {
      // Back from Try: on the screen that was open on the board (selected — its layers in Layers, ready to edit)
      const s = stage.tryScreen();
      state.mode = stage.lastMode || 'edit';
      if (s.id !== state.screen) select({ type: 'screen', id: s.id });
    }
    stage.setMode(m);
  }
  stage.save();
  markMode();
  stage.placeTry();  // (once the Try box is shown: it is measured)
  emit('mode');
  emit('view');
  status();
}
for (const b of $('mode-slide').querySelectorAll('.slide-opt')) b.onclick = () => setMode(b.dataset.mode);
// (the same buttons on a whole screen's page: whole.js)
$('zoom-in').onclick = () => (wholeOpen() ? zoomWhole(1.25) : stage.zoomBy(1.25));
$('zoom-out').onclick = () => (wholeOpen() ? zoomWhole(1 / 1.25) : stage.zoomBy(1 / 1.25));
$('zoom-fit').onclick = $('zoom-val').onclick = () => (wholeOpen() ? fitWhole() : stage.fit());  // (the number itself: fit again)
$('undo').onclick = doUndo;
$('redo').onclick = doRedo;
$('add-screen').onclick = () => { const s = addScreen(stage); select({ type: 'screen', id: s.id }); stage.focus(s); };
$('reset').onclick = () => {
  if (confirm(T('Start again from an empty watch face? (Undo brings your screens back.)'))) resetToDefault();
};

// ---------- Keys ----------
document.addEventListener('keydown', (e) => {
  if (e.target.closest('input, select, textarea') || startOpen() || wholeOpen()) return;
  if (e.code === 'Space') { stage.spaceHeld = true; return; }
  const cmd = e.metaKey || e.ctrlKey;
  if (cmd && e.key.toLowerCase() === 'z') return e.preventDefault(), e.shiftKey ? doRedo() : doUndo();
  if (cmd && e.key.toLowerCase() === 'y') return e.preventDefault(), doRedo();
  if (state.mode === 'try') return;
  const l = selected();
  if (cmd && e.key.toLowerCase() === 'd' && fromYoutube()) return e.preventDefault();  // (nothing new in a YouTube copy)
  if (cmd && e.key.toLowerCase() === 'd' && l) return e.preventDefault(), duplicate(l.id);
  // The watch's own quick settings panel (shade.js): an item of it — Delete, ⌘D, the arrows, Esc are the item's
  const qi = state.sel?.item;
  if (l?.type === 'shade' && SHADE_OWN && qi != null && shadeItems(l)[qi]) {
    const edit = (fn, key) => change(() => { ownItems(l); fn(); }, key ? { key: l.id + key } : { structure: true });
    if (e.key === 'Escape') return select({ type: 'layer', id: l.id });
    if (e.key === 'Backspace' || e.key === 'Delete') return e.preventDefault(), select({ type: 'layer', id: l.id }), edit(() => { l.items.splice(qi, 1); });
    if (cmd && e.key.toLowerCase() === 'd') {
      e.preventDefault();
      edit(() => { l.items.push({ ...l.items[qi], x: l.items[qi].x + 16, y: l.items[qi].y + 16 }); });
      return select({ type: 'layer', id: l.id, item: l.items.length - 1 });
    }
    const step = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[e.key];
    if (step) {
      e.preventDefault();
      const k = e.shiftKey ? 10 : 1;
      return edit(() => { l.items[qi].x += step[0] * k, l.items[qi].y += step[1] * k; }, 'qsnudge');
    }
  }
  if (e.key === 'Escape') return select(null);
  if ((e.key === 'Backspace' || e.key === 'Delete') && l) return e.preventDefault(), remove(l.id);
  if ((e.key === 'Backspace' || e.key === 'Delete') && state.sel?.type === 'link') {
    const l = layerById(state.sel.id);
    return e.preventDefault(), change(() => { l.tap = null; }, { structure: true }), select(null);
  }
  if ((e.key === 'Backspace' || e.key === 'Delete') && state.sel?.type === 'main') {
    return e.preventDefault(), change((p) => { p.main = null; }, { structure: true }), select(null);
  }
  if (e.code === 'Digit1' && e.shiftKey) return stage.fit();
  // Edit, no layer picked: ← → — as the arrows over the screen: its pages (a screen with pages), then back and forward
  if ((e.key === 'ArrowLeft' || e.key === 'ArrowRight') && !l && state.mode === 'edit') {
    return e.preventDefault(), e.key === 'ArrowRight' ? stage.stepRight() : stage.stepLeft();
  }
  if (!cmd && !e.altKey && e.key === '1') return setMode('edit');
  if (!cmd && !e.altKey && e.key === '2') return setMode('map');
  if (!cmd && !e.altKey && e.key === '3') return setMode('try');
  // A title or a card of a list: ↑ ↓ — a place up or down in it (the list places it: it doesn't move by pixels)
  if ((e.key === 'ArrowUp' || e.key === 'ArrowDown') && l && LISTED.has(l.type)) {
    e.preventDefault();
    const k = listed(screenOf(l.id)).indexOf(l);
    if (k >= 0) moveInList(l.id, k + (e.key === 'ArrowUp' ? -1 : 1));
    return;
  }
  const arrows = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };
  if (arrows[e.key] && l && !stuck(l)) {
    e.preventDefault();
    const [x, y] = arrows[e.key], k = e.shiftKey ? 10 : 1;
    change(() => { l.dx += x * k, l.dy += y * k; }, { key: l.id + 'nudge' });
  }
});
document.addEventListener('keyup', (e) => { if (e.code === 'Space' && stage) stage.spaceHeld = false; });

window.popka = { state, get stage() { return stage; }, engines };  // for the console and for tests

start().catch((e) => {
  noteUntil = Infinity;
  $('status').textContent = T('Could not start: {0} — is studio.py running?', e.message);
  openingFailed($('status').textContent, true);
  console.error(e);
});
