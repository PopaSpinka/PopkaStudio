// pieces.js — what people make with PopkaStudio: a folder each, development/<name>/ (studio/pieces.py reads them, the
// firmware's side is piece.h). Here: the list of them for this board, as they are now — asked again every two seconds,
// so a piece being written (by a person or by an AI assistant, in any editor) shows its new fields at once and its new
// code as soon as the page's engine is built with it (~20 s, with Emscripten here; without — the piece's place and
// name, and the board itself after a Load).
//
// A layer of the project that is a piece: {type: 'piece', piece: its id, vals: {its fields, by their names}, scale, dx,
// dy…}. Nothing else in the studio knows any piece by name.
import { BOARD, TW, TH } from './screen.js';
import { RU, learn } from './i18n.js';

const list = new Map();      // id -> the piece as studio.py gave it (a broken passport: with the fields it had before)
export const made = { can: false, home: '', has: {}, bad: {} };  // can — the page's engine can be built here; home — the
// person's own folder; has, bad — what the engine on the page was built with, and what did not compile: id -> its stamp
const heard = new Set();
export const onPieces = (fn) => heard.add(fn);  // fn({list — another list, or a field, code — the engine is old})
export const tellPieces = () => { for (const fn of heard) fn({ list: true }); };  // (read anew by someone's loadPieces)

export const pieceOf = (id) => list.get(id);
export const pieces = () => [...list.values()];
export const layerPieces = () => pieces().filter((p) => p.form === 'layer');
// What stands on the start window instead, at a board: whole screens and ready projects
export const bigPieces = (board) => pieces().filter((p) => p.form !== 'layer' && p.form && (!p.boards || p.boards.includes(board)));
// … and a whole screen that names a shelf of Home ("shelf": "Built-in") — a tile there too; a click opens its page (start.js)
export const shelfScreens = (shelf) => pieces().filter((p) => p.form === 'screen' && p.shelf === shelf && fits(p));
let opener = null;
export const onOpenScreen = (fn) => { opener = fn; };
export const showScreen = (p) => opener?.(p);
export const fits = (p) => !p.boards || p.boards.includes(BOARD.id);
// Its words in the studio's language: its own Russian ones (piece.json "ru"), else as they are — the page's dictionary
// has the common ones (i18n.js)
export const say = (p, word) => (RU && p.ru?.words?.[word]) || word;
export const pieceName = (p) => (RU && p.ru?.name) || p.name;
export const pieceAbout = (p) => (RU && p.ru?.about) || p.about;
// What is wrong with it, a line: its passport — or its code, as it was when the engine was built
export const troubleOf = (p) => p.error || (made.bad[p.id]?.stamp === p.stamp ? made.bad[p.id].error : '');
// Where that is: {file, line (0 — all of it)} — "tea.ino, line 24: …", "piece.json: … line 5 column 3 …"; null — not said
export function troubleAt(text) {
  const m = /^([^\s,:]+\.\w+), line (\d+): /.exec(text) || /^(piece\.json): .*\bline (\d+) column /.exec(text) || /^([^\s,:]+\.\w+): /.exec(text);
  return m && { file: m[1], line: +m[2] || 0 };
}
// The engine on the page has it as it is now
export const drawn = (p) => made.has[p.id] === p.stamp;

// ---------- Its fields: a layer's values, and the numbers the firmware reads (studio/pieces.py values(), numbers() —
// the same, to the bit: FaceLayer's colors c, c2, c3, its texts t, u; p, p2, p3 — everything else, packed) ----------
const near = (f, v) => {
  const n = Math.round((Math.min(Math.max(v, f.min), f.max) - f.min) / f.step);
  return Math.round((f.min + n * f.step) * 1e6) / 1e6;
};
export function valueOf(l, f) {
  const v = l.vals && Object.hasOwn(l.vals, f.key) ? l.vals[f.key] : f.value;
  if (f.kind === 'color') return typeof v === 'string' && /^#[0-9a-fA-F]{6}$/.test(v) ? v.toUpperCase() : f.value;
  if (f.kind === 'text') return typeof v === 'string' ? v : f.value;
  if (f.kind === 'switch') return !!v;
  if (f.kind === 'choice') return f.of.includes(v) ? v : f.value;
  return typeof v === 'number' && Number.isFinite(v) ? near(f, v) : f.value;
}
export function pieceNumbers(l) {
  const c = [0, 0, 0], t = ['', ''], w = [0, 0, 0];
  for (const f of list.get(l.piece)?.fields || []) {
    const v = valueOf(l, f);
    if (f.kind === 'color') c[f.slot] = parseInt(v.slice(1), 16);
    else if (f.kind === 'text') t[f.slot] = v;
    else w[f.word] += (f.kind === 'switch' ? +v : f.kind === 'choice' ? f.of.indexOf(v) : Math.round((v - f.min) / f.step)) * 2 ** f.shift;
  }
  return { c: c[0], c2: c[1], c3: c[2], t: t[0], u: t[1], p: w[0], p2: w[1], p3: w[2], sp: 0, i: l.piece };
}
// The size and the place a new layer of it has on this screen: as on the one it was drawn for
export const fitOf = (p) => (p.made_for ? Math.round((Math.min(TW, TH) / p.made_for) * 100) / 100 : 1);
export const placeOf = (p) => ({ dx: Math.round(p.at[0] * TW), dy: Math.round(p.at[1] * TH) });

// ---------- The list from studio.py ----------
let last = '', asking = null;
export function loadPieces() {
  asking ??= (async () => {
    try {
      const r = await fetch('/api/pieces', { cache: 'no-store' });
      if (!r.ok) return false;
      const j = await r.json(), text = JSON.stringify(j);
      if (text === last) return false;
      last = text;
      made.can = j.can, made.home = j.home;
      const was = new Map(list);
      list.clear();
      for (const p of j.pieces) {
        const old = was.get(p.id), half = p.error && old && (p.form === 'layer' ? !p.fields.length && old.fields.length : p.error.startsWith('piece.json'));
        // (its passport is being written: half a line is no reason to lose what it had a moment ago)
        list.set(p.id, half ? { ...old, error: p.error, stamp: p.stamp, edited: p.edited, pictured: p.pictured } : p);
        if (p.ru?.name) learn({ [p.name]: p.ru.name });  // (a layer keeps the English name in the project: shown in Russian)
      }
      return true;
    } catch (e) { return false; } finally { asking = null; }  // (studio.py is not running: the list as it was)
  })();
  return asking;
}

// The engine on the page: which pieces it has (engine.js, with its code)
export function engineHas(j) {
  made.has = j.pieces || {}, made.bad = j.bad || {};
}
// The pieces for this board the engine has not got as they are now ('' — it has them all, or it can't be built here);
// asked for once: a build that brought nothing new is asked for again only when something changes
let asked = '';
const lacking = () => (made.can ? layerPieces().filter((p) => fits(p) && !p.error && !drawn(p) && made.bad[p.id]?.stamp !== p.stamp).map((p) => p.id + p.stamp).join() : '');
export const engineAsked = () => { asked = lacking(); };

export function watchPieces() {
  setInterval(async () => {
    if (document.visibilityState !== 'visible') return;
    const changed = await loadPieces(), want = lacking(), old = want !== '' && want !== asked;
    if (changed || old) for (const fn of heard) fn({ list: changed, code: old });
  }, 2000);
}

// ---------- A new one, and one's own copy: a folder of its own, made by studio.py ----------
async function ask(body) {
  const r = await fetch('/api/pieces', { method: 'POST', body: JSON.stringify(body) }), j = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(j.error || String(r.status));
  await loadPieces();
  return j.id;
}
export const newPiece = (name) => ask({ new: name, board: BOARD.id });
export const newScreen = (name, board, way) => ask({ new: name, form: 'screen', board, way });  // (a whole one, for this board)
export const copyPiece = (id, name) => ask({ copy: id, name });
export const renamePiece = (id, name) => ask({ rename: id, name, ru: RU });  // (RU: its Russian name, if it has one)
export const deletePiece = (id) => ask({ delete: id });  // (into development/.trash)
export const openFolder = (id) => fetch('/api/pieces', { method: 'POST', body: JSON.stringify({ open: id }) }).catch(() => {});
// One of its files — in the person's code editor, at that line (studio.py: open_file)
export const openFile = (id, file, line = 0) => fetch('/api/pieces', { method: 'POST', body: JSON.stringify({ open: id, file, line }) }).catch(() => {});
