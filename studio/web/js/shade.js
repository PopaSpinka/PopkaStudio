// shade.js — the rectangular watch's own quick settings panel in the editor (the 2.06: shade_watch.h; picked in
// web/mockups/watch206-shade.html, 26 Nov 2026): what the shade layer keeps, today's panel as items, the presets, and the
// lines the engine and the board take (the command qs — studio.py qs_lines makes the same for Load and Live).
//
// The layer keeps (once it is edited — before that the firmware's own today's panel):
//   items  — [{k: 'b' a button | 's' a slider | 'm' the player (2nd round's 2A) | 'v' the robot vacuum (3 Dec 2026: look c — the cell,
//             b — the Vacuum app's slider (fixed size), t — the taffy Mop | Dock | Vacuum), x, y, w, h (screen px, free — 2C), …}]: a button's shape (c r p s), icon
//            (QS_ICONS), colours (color off, on, ink off, onink; '' — the accent's), isize, tsize, label (n i u), text,
//            sub ('~' — its state), tap and hold (QS_ACTIONS or 's:<screen id>'), morph; a slider's look (seg fill col),
//            what (b v), color, on, ink
//   status — {where: t | b | n, bat: i | d | r, size, ink, chip, left: [piece…], right: [piece…]} (the chip: left only)
//   side   — 'tall' | 'wide': which way up its items were laid out (another way: moved over by convertItems)
//   own    — own icons (2nd round's 4A): [{id, hex: 48 rows of 48 hex digits — a 48 × 48 mask, 4 bits a pixel}]; a button's
//            icon 'own:<id>' is one of them
//   pages  — [{id, name}] from the left (2nd round's 1A; none — one page): 'main' comes out first; an item's page — its pg
//   marks  — the 2.06's (3 Dec 2026): {dots: {x, y, s}, name: {x, y, s}} — where the pages' dots and the page's name are
//            (their middles, screen px) and their sizes (the dots' %, the name's letters px); none — the board's own
// The 2.06 (3 Dec 2026, web/mockups/watch206-shade-status.html, B): the status line is the firmware's own — at the bottom
// the battery's chip, the phone's beside it with System → App — nothing in it to set; its default panel is the brightness
import WORDS_RU from './words-ru.json' with { type: 'json' };
import { TW, TH, CX, WATCH, ROUND, POPKAWATCH, lacks, widthOf } from './screen.js';

// The 2.06, and since 2 Dec 2026 the round boards (web/mockups/round-shade-custom.html: 1B items anywhere inside the
// glass, 2A the arc slider, 3C the status line along the top arc, 4A their old Wear OS panel is the default as items)
export const SHADE_OWN = WATCH || ROUND;
export const sideNow = () => (ROUND ? 'round' : TW > TH ? 'wide' : 'tall');
const DISC = 466;  // the round numbers here are a 466 px disc's; a smaller one (the LCD 1.85B: 360) takes its part of them
export const sz = (v) => (ROUND ? Math.trunc(v * TW / DISC) : v);  // (shade_watch.h: (int)HALO_SZ — the same; on a 466 the number itself)
const SIZE = { wide: [502, 410], tall: [410, 502], round: ROUND ? [TW, TH] : [DISC, DISC] };

// The icons a button may have (studio.py QS_ICONS — the same names; Bluetooth is Font Awesome's brands)
export const QS_ICONS = [
  ['wifi', 0xf1eb], ['bluetooth', 0xf294], ['volume-high', 0xf028], ['volume-low', 0xf027], ['volume-xmark', 0xf6a9], ['bell', 0xf0f3],
  ['bell-slash', 0xf1f6], ['moon', 0xf186], ['sun', 0xf185], ['clock', 0xf017], ['power-off', 0xf011], ['lock', 0xf023],
  ['lock-open', 0xf3c1], ['lightbulb', 0xf0eb], ['house', 0xf015], ['music', 0xf001], ['play', 0xf04b], ['pause', 0xf04c],
  ['forward', 0xf04e], ['backward', 0xf04a], ['microphone', 0xf130], ['radio', 0xf8d7], ['stopwatch', 0xf2f2], ['hourglass', 0xf254],
  ['person-walking', 0xf554], ['heart', 0xf004], ['bolt', 0xf0e7], ['plane', 0xf072], ['gear', 0xf013], ['fan', 0xf863], ['plug', 0xf1e6],
  ['tv', 0xf26c], ['door-open', 0xf52b], ['key', 0xf084], ['star', 0xf005], ['eye', 0xf06e], ['eye-slash', 0xf070],
  ['circle-half-stroke', 0xf042], ['hand', 0xf256], ['gamepad', 0xf11b], ['robot', 0xf544], ['calendar', 0xf133], ['phone', 0xf095],
  ['envelope', 0xf0e0], ['headphones', 0xf025], ['camera', 0xf030], ['location-dot', 0xf3c5], ['traffic-light', 0xf637], ['cloud-sun', 0xf6c4],
  ['temperature-half', 0xf2c9], ['droplet', 0xf043], ['fire', 0xf06d], ['mug-hot', 0xf7b6], ['car', 0xf1b9], ['mobile-screen', 0xf3cf],
  ['arrows-rotate', 0xf021], ['sliders', 0xf1de], ['battery-full', 0xf240], ['shoe-prints', 0xf54b], ['laptop-code', 0xf5fc],
];
const ICON_CP = Object.fromEntries(QS_ICONS);
export const BRANDS = new Set(['bluetooth']);
export const glyph = (name) => (ICON_CP[name] ? String.fromCodePoint(ICON_CP[name]) : '');
// (a board without a radio — the RP2350's: what tells of Wi-Fi, Bluetooth or what they bring is not offered)
const heard = ([v]) => !lacks('wifi') || !['wifi', 'bt', 'wx', 'studio'].includes(v);
// What a tap or a hold does (shade_watch.h QA_*, SI_*); a screen of the project — 's:<id>'
export const QS_ACTIONS = [['', 'Nothing'], ['wifi', 'Wi-Fi: sync now'], ['mute', 'Mute'], ['aod', 'Always On'], ['off', 'Screen off'],
  ['lock', 'Lock'], ['vol', 'Volume screen'], ['studio', 'Studio'], ['theme', 'Theme: one colour'], ['nfs', 'Map: NFS ⇄ Classic'], ['mapc', 'Map: classic mode'], ['roam', 'Map: free ride, no route'], ['maphome', 'Map: home mark'], ['mapdemo', 'Map: demo ride'],
  ['mapsigns', 'Map: traffic lights and stops'],
].filter(heard);
// The status line's pieces (shade_watch.h QP_NAME)
export const QS_PIECES = [['time', 'Time'], ['date', 'Date'], ['bat', 'Battery'], ['pct', 'Battery %'], ['wifi', 'Wi-Fi'], ['bt', 'Bluetooth'],
  ['steps', 'Steps'], ['wx', 'Weather'], ['mute', 'Muted'], ['chg', 'Charging'], ['aod', 'Always On']].filter(heard);
export const PIECE_ICON = { time: 'clock', date: 'calendar', bat: 'battery-full', pct: 'battery-full', wifi: 'wifi', bt: 'bluetooth', steps: 'shoe-prints',
  wx: 'cloud-sun', mute: 'volume-xmark', chg: 'bolt', aod: 'clock' };
export const SHAPES = [['c', 'Circle'], ['r', 'Rounded'], ['p', 'Pill'], ['s', 'Square']];
export const SLIDER_LOOKS = [['seg', 'Segments'], ['fill', 'Fill'], ['col', 'Column'], ...(ROUND ? [['arc', 'Arc']] : [])];
// An arc slider's box (the round board): its frame along the glass, at the top or the bottom — 52 px thick, ±50°
// (shade_watch.h qs_arc_fit finds the arc back from it)
export const arcBox = (bottom) => { const x = sz(57), y = sz(333), h = sz(122); return { x, y: bottom ? y : TH - y - h, w: TW - 2 * x, h }; };

// Today's panel (3A) as items — shade_watch.h qs_default, studio.py qs_default_items: the same numbers
export function shadeDefault(side = sideNow()) {
  const [sx, sy, sw, sh, bx, by, bw, bh, dx, dy] = side === 'round' ? [73, 52, 320, 78, 42, 140, 122, 102, 130, 110].map(sz)
    : side === 'wide' ? [22, 34, 458, 84, 22, 130, 146, 100, 156, 110] : [14, 58, 382, 90, 14, 168, 122, 108, 130, 120];
  const items = [{ k: 's', x: sx, y: sy, w: sw, h: sh, look: 'seg', what: 'b' }];
  if (side !== 'round') return items;  // (the 2.06 since 3 Dec 2026: the brightness alone — studio.py, shade_watch.h the same)
  [['wifi', 'wifi'], ['volume-xmark', 'mute'], ['clock', 'aod'], ['power-off', 'off'], ['lock', 'lock'], ['volume-high', 'vol']].forEach(([icon, tap], k) =>
    items.push({ k: 'b', x: bx + (k % 3) * dx, y: by + Math.floor(k / 3) * dy, w: bw, h: bh, shape: 'p', icon, isize: sz(30), tsize: sz(19), label: 'n', tap, morph: true }));
  return items;
}
export const statusDefault = () => ({ where: 'b', bat: 'i', size: 18, ink: '', chip: '', left: lacks('wifi') ? ['bat', 'pct'] : ['bat', 'pct', 'wifi'], right: [] });
export const shadeItems = (l) => l.items || shadeDefault();
// The pages from the left (one — the main one alone); the page being edited (the editor's, not saved) and its items
export const pagesOf = (l) => (l.pages?.length ? l.pages : [{ id: 'main', name: 'Main' }]);
const pageNow = { id: 'main' };
export const editPage = (l) => (pagesOf(l).some((p) => p.id === pageNow.id) ? pageNow.id : 'main');
export const setEditPage = (id) => { pageNow.id = id; };
export const onPage = (it, pg) => (it.pg || 'main') === pg;
export const shadeStatus = (l) => l.status || statusDefault();
// The pages' dots and the page's name: where they are and their sizes (the board's own places — shade_watch.h
// QS_DOTS_Y, QS_LINE_Y; the name's letters as the status line's, 18 px)
export const MARK_SIZE = { dots: [40, 300, 100], name: [10, 40, 18] };  // [min, max, default]
export function marksOf(l) {
  const wide = sideNow() === 'wide', m = l.marks || {};
  const d = { x: TW / 2, y: wide ? 401 : 489, s: 100, ...(m.dots || {}) }, n = { x: TW / 2, y: wide ? 30 : 32, s: 18, ...(m.name || {}) };
  return { dots: d, name: n };
}
// Inside a change: the layer takes today's panel as its own items before the first edit
export function ownItems(l) {
  if (!l.items) l.items = shadeDefault(), l.status = statusDefault(), l.side = sideNow();
  if (!l.status) l.status = statusDefault();
  return l.items;
}

// Items laid out the other way up: moved and sized by the screens' proportions (each edge kept inside the glass)
export function convertItems(items, from, to) {
  if (!from || from === to) return items.map((it) => ({ ...it }));
  const [W0, H0] = SIZE[from] || SIZE.tall, [W1, H1] = SIZE[to] || SIZE.tall;
  const kx = W1 / W0, ky = H1 / H0;
  return items.map((it) => ({ ...it, x: Math.round(it.x * kx), y: Math.round(it.y * ky), w: Math.round(it.w * kx), h: Math.round(it.h * ky) }));
}
// A panel's file from a disc of another size (it says its board): its items, icons and letters at this one's
export function toDisc(p) {
  const k = ROUND && p.side === 'round' ? TW / (widthOf(p.board) || TW) : 1;
  if (k === 1) return p;
  return { ...p, items: p.items.map((it) => ({ ...it, ...Object.fromEntries(['x', 'y', 'w', 'h', 'isize', 'tsize'].filter((f) => it[f] !== undefined).map((f) => [f, Math.round(it[f] * k)])) })) };
}

// ---------- The built-in presets: Default alone (Pills, Tiles, Minimal removed 2 Dec 2026 — the user's own saved ones stay) ----------
// A preset for this side: {id, name, color, items, status, side}
export function builtinPresets(side = sideNow()) {
  return [{ id: 'default', name: 'Default', color: '#A8C7FA', items: shadeDefault(side), status: statusDefault(), side, builtin: true }];
}
// What a shade is now, as a preset to save (its accent too)
export const presetOf = (l, name) => ({ name, color: l.color, items: JSON.parse(JSON.stringify(shadeItems(l))), status: { ...shadeStatus(l) }, side: l.side || sideNow(),
  ...(l.pages?.length > 1 ? { pages: JSON.parse(JSON.stringify(l.pages)), ...(l.marks ? { marks: JSON.parse(JSON.stringify(l.marks)) } : {}) } : {}), ...(l.own?.length ? { own: JSON.parse(JSON.stringify(l.own)) } : {}) });
// A preset onto the layer (inside a change): its items for this side, its status line, its accent
export function applyPreset(l, p) {
  l.items = convertItems(p.items, p.side, sideNow());
  l.status = { ...statusDefault(), ...p.status };
  l.side = sideNow();
  if (p.pages?.length > 1) l.pages = JSON.parse(JSON.stringify(p.pages));
  else delete l.pages;
  if (p.pages?.length > 1 && p.marks) l.marks = JSON.parse(JSON.stringify(p.marks));
  else delete l.marks;
  if (p.own?.length) l.own = JSON.parse(JSON.stringify(p.own));
  else delete l.own;
  if (p.color) l.color = p.color;
}

// ---------- The lines (shade_watch.h, the command qs; studio.py qs_lines — the same) ----------
const col = (v) => (v ? v.replace('#', '').toUpperCase() : '-');
const clean = (t, n = 47) => {  // (shade_watch.h QsItem: the name 48 bytes, the line 40 — a Russian letter takes 2)
  let s = (t || '').replace(/[|\n\r]/g, '');
  while (new TextEncoder().encode(s).length > n) s = s.slice(0, -1);
  return s.replace(/ (#[0-9a-f]{2})$/i, '$1');  // (" #1f" at a line's end is its sum: studio.py the same)
};
export function shadeLines(l, screens, projRu = false) {
  if (!l.items) return [];
  // (its words in Russian where the panel speaks it — words-ru.json; studio.py qs_lines the same)
  const ru = l.words === 'ru' || (l.words !== 'en' && projRu);
  const say = (w) => (ru && typeof w === 'string' && w !== '_' && Object.hasOwn(WORDS_RU, w) ? WORDS_RU[w] : w);
  const index = new Map(screens.map((s, i) => [s.id, i]));
  const act = (a) => {
    if (!a) return '-';
    if (a.startsWith('s:')) { const i = index.get(a.slice(2)) ?? -1; return i > 0 ? 's' + i : '-'; }
    return QS_ACTIONS.some(([v]) => v && v === a) ? a : '-';
  };
  const st = shadeStatus(l), pieces = (ps) => (ps || []).filter((p) => QS_PIECES.some(([k]) => k === p)).join(',') || '-';
  // (PopkaWatch: no battery chip in the panel — studio.py clean_screens the same)
  const out = ['reset', `st ${POPKAWATCH ? 'n' : st.where || 'b'} ${st.bat || 'i'} ${Math.round(st.size || 18)} ${col(st.ink)} ${col(st.chip)} ${pieces(st.left)} ${pieces(st.right)}`];
  const pages = pagesOf(l).slice(0, 6), pi = new Map(pages.map((p, k) => [p.id, k])), main = pi.get('main') ?? 0;
  if (pages.length > 1) {
    out.push(`pg ${pages.length} ${main}` + pages.map((p) => '|' + clean(say(p.name)).slice(0, 15)).join(''));
    const d = l.marks?.dots || {}, n = l.marks?.name || {}, v = (o, k) => (typeof o[k] === 'number' ? Math.round(o[k]) : '-');
    out.push(`pl ${v(d, 'x')} ${v(d, 'y')} ${v(d, 's')} ${v(n, 'x')} ${v(n, 'y')} ${v(n, 's')}`);  // (studio.py qs_lines — the same)
  }
  if (typeof l.unlock === 'number' && Math.round(l.unlock) !== 6) out.push(`lk ${Math.max(0, Math.min(30, Math.round(l.unlock)))}`);  // (studio.py qs_lines — the same)
  if (l.motion === 'fade') out.push('mo f');  // (round: it comes as the gallery does; studio.py qs_lines the same)
  const page = (it) => pi.get(it.pg || 'main') ?? main;
  const own = (l.own || []).slice(0, 12), oi = new Map(own.map((o, k) => [o.id, k]));
  own.forEach((o, k) => {  // (the masks first: three rows a line)
    out.push(`ic ${k}`);
    for (let r = 0; r < 48; r += 3) out.push(`ib ${k} ${r} ${o.hex.slice(r, r + 3).join('')}`);
  });
  const iconOf = (it) => (it.icon?.startsWith('own:') ? (oi.has(it.icon.slice(4)) ? 'o' + oi.get(it.icon.slice(4)) : '0') : (ICON_CP[it.icon] || 0).toString(16));
  l.items.slice(0, 24).forEach((it, i) => {
    const box = ['x', 'y', 'w', 'h'].map((k) => Math.round(it[k])).join(' ');
    if (it.k === 'v') out.push(`v ${i} ${box} ${it.look === 'b' || it.look === 't' ? it.look : 'c'} ${page(it)} ${col(it.color)}`);  // (studio.py qs_lines — the same)
    else if (it.k === 'm') out.push(`m ${i} ${box} ${col(it.color)} ${col(it.on)} ${col(it.ink)} ${page(it)}`);
    else if (it.k === 's') out.push(`s ${i} ${box} ${it.look || 'seg'} ${it.what || 'b'} ${col(it.color)} ${col(it.on)} ${col(it.ink)} ${page(it)}`);
    else out.push(`b ${i} ${box} ${it.shape || 'p'} ${iconOf(it)} ${col(it.color)} ${col(it.on)} ${col(it.ink)} ${col(it.onink)} `
      + `${Math.round(it.isize || 30)} ${Math.round(it.tsize || 19)} ${it.label || 'n'} ${act(it.tap)} ${act(it.hold)} ${it.morph === false ? 0 : 1} ${page(it)}|${clean(say(it.text))}|${clean(say(it.sub), 39)}`);
  });
  out.push(`n ${Math.min(24, l.items.length)}`);
  return out;
}
// A new item where there is room: the first free spot on a 16 px grid inside the glass (or the middle)
export function freeSpot(items, w, h, side = sideNow()) {
  const [W, H] = SIZE[side] || SIZE.tall;
  const hit = (x, y) => items.some((o) => x < o.x + o.w + 6 && x + w + 6 > o.x && y < o.y + o.h + 6 && y + h + 6 > o.y);
  for (let y = 56; y + h <= H - 40; y += 8)
    for (let x = 14; x + w <= W - 14; x += 8) if (!hit(x, y) && (side !== 'round' || inGlass({ x, y, w, h }))) return [x, y];
  return [Math.round((W - w) / 2), Math.round((H - h) / 2)];
}

// ---------- Back from the watch (2nd round's 3.1A: the panel edited on it — qs dump): its lines → the layer's items ----------
export function fromLines(lines, screens, own = []) {
  const CP = Object.fromEntries(QS_ICONS.map(([n, c]) => [c, n]));
  const col = (w) => (w && w !== '-' ? '#' + w.toUpperCase() : '');
  const act = (w) => (!w || w === '-' ? '' : /^s\d+$/.test(w) ? (screens[+w.slice(1)] ? 's:' + screens[+w.slice(1)].id : '') : w);
  const out = { items: [], status: statusDefault(), pages: null };
  let pages = null;
  for (const line of lines) {
    const [head, ...texts] = line.split('|'), w = head.trim().split(/\s+/);
    if (w[0] === 'st') {
      out.status = { where: w[1], bat: w[2], size: +w[3] || 18, ink: col(w[4]), chip: col(w[5]),
        left: w[6] && w[6] !== '-' ? w[6].split(',') : [], right: w[7] && w[7] !== '-' ? w[7].split(',') : [] };
    } else if (w[0] === 'pl') {  // (the dots' and the name's places)
      const v = (k) => (w[k] && w[k] !== '-' ? +w[k] : undefined), d = { x: v(1), y: v(2), s: v(3) }, n = { x: v(4), y: v(5), s: v(6) };
      const keep = (o) => Object.fromEntries(Object.entries(o).filter(([, x]) => x !== undefined));
      out.marks = { dots: keep(d), name: keep(n) };
    } else if (w[0] === 'lk') {
      out.unlock = +w[1] || 0;
    } else if (w[0] === 'pg') {
      const n = +w[1], main = +w[2];
      pages = Array.from({ length: n }, (_, k) => ({ id: k === main ? 'main' : 'p' + k, name: (texts[k] || '').trim() }));
    } else if (w[0] === 'b' || w[0] === 's' || w[0] === 'm' || w[0] === 'v') {
      const [x, y, wd, ht] = w.slice(2, 6).map(Number), it = { k: w[0], x, y, w: wd, h: ht };
      if (w[0] === 'v') Object.assign(it, { look: w[6] === 'b' || w[6] === 't' ? w[6] : 'c', pg: +w[7] || 0, color: col(w[8]) });
      else if (w[0] === 'm') Object.assign(it, { color: col(w[6]), on: col(w[7]), ink: col(w[8]), pg: +w[9] || 0 });
      else if (w[0] === 's') Object.assign(it, { look: w[6], what: w[7], color: col(w[8]), on: col(w[9]), ink: col(w[10]), pg: +w[11] || 0 });
      else Object.assign(it, { shape: w[6], icon: w[7].startsWith('o') ? (own[+w[7].slice(1)] ? 'own:' + own[+w[7].slice(1)].id : 'star') : CP[parseInt(w[7], 16)] || 'star', color: col(w[8]), on: col(w[9]), ink: col(w[10]), onink: col(w[11]),
        isize: +w[12], tsize: +w[13], label: w[14], tap: act(w[15]), hold: act(w[16]), morph: w[17] !== '0', pg: +w[18] || 0,
        text: (texts[0] || '').trim(), sub: (texts[1] || '').trim() });
      out.items.push(it);
    }
  }
  for (const it of out.items) {  // (pages by number → by id)
    const k = it.pg;
    delete it.pg;
    if (pages && pages[k] && pages[k].id !== 'main') it.pg = pages[k].id;
  }
  if (pages && pages.length > 1) out.pages = pages;
  else delete out.marks;
  return out;
}

// ---------- Own icons (2nd round's 4A): a picture → a 48 × 48 mask, 4 bits a pixel, its rows in hex ----------
// A picture with transparency: its transparency; without (a drawing on a ground): what differs from the ground — the
// darker on a light ground, the lighter on a dark one. It fills 44 px of the 48, its shape kept
export async function iconFromFile(file) {
  const url = URL.createObjectURL(file);
  try {
    const img = await new Promise((ok, no) => { const i = new Image(); i.onload = () => ok(i); i.onerror = no; i.src = url; });
    const c = document.createElement('canvas');
    c.width = c.height = 48;
    const g = c.getContext('2d', { willReadFrequently: true });
    const k = 44 / Math.max(img.naturalWidth || 48, img.naturalHeight || 48), w = (img.naturalWidth || 48) * k, h = (img.naturalHeight || 48) * k;
    g.imageSmoothingQuality = 'high';
    g.drawImage(img, (48 - w) / 2, (48 - h) / 2, w, h);
    const d = g.getImageData(0, 0, 48, 48).data;
    // (inside the picture only — not the margin round it)
    const x0 = Math.ceil((48 - w) / 2), y0 = Math.ceil((48 - h) / 2), x1 = Math.floor((48 + w) / 2) - 1, y1 = Math.floor((48 + h) / 2) - 1;
    let clear = 0, all = 0;
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) all++, (clear += d[(y * 48 + x) * 4 + 3] < 250 ? 1 : 0);
    const lum = (x, y) => { const i = (y * 48 + x) * 4; return (0.299 * d[i] + 0.587 * d[i + 1] + 0.114 * d[i + 2]) / 255; };
    let edge = 0, en = 0;
    for (let x = x0; x <= x1; x++) edge += lum(x, y0) + lum(x, y1), en += 2;
    for (let y = y0; y <= y1; y++) edge += lum(x0, y) + lum(x1, y), en += 2;
    const dark = edge / Math.max(1, en) < 0.5, alphaOnly = clear > all * 0.05;
    // what each pixel is of the mask; then stretched — its strongest pixel full (a coloured drawing on white is not half-lit)
    const m = new Float32Array(48 * 48);
    let top = 0;
    for (let k = 0; k < 48 * 48; k++) {
      const i = k * 4, a = d[i + 3] / 255, l = (0.299 * d[i] + 0.587 * d[i + 1] + 0.114 * d[i + 2]) / 255;
      m[k] = alphaOnly ? a : (dark ? l : 1 - l) * a;
      top = Math.max(top, m[k]);
    }
    const k4 = top > 0.05 ? 15 / top : 15;
    const hex = [];
    for (let y = 0; y < 48; y++) {
      let row = '';
      for (let x = 0; x < 48; x += 2) {
        const v = (px) => Math.max(0, Math.min(15, Math.round(m[y * 48 + px] * k4)));
        row += ((v(x) << 4) | v(x + 1)).toString(16).padStart(2, '0');
      }
      hex.push(row);
    }
    return { id: 'o' + Date.now().toString(36), hex };
  } finally {
    URL.revokeObjectURL(url);
  }
}
// Its picture for the editor (white on clear, 48 px)
export function ownPicture(o, size = 26) {
  const c = document.createElement('canvas');
  c.width = c.height = 48;
  const g = c.getContext('2d'), im = g.createImageData(48, 48);
  o.hex.forEach((row, y) => {
    for (let x = 0; x < 48; x++) {
      const b = parseInt(row.slice((x >> 1) * 2, (x >> 1) * 2 + 2), 16), v = x & 1 ? b & 15 : b >> 4, i = (y * 48 + x) * 4;
      im.data[i] = im.data[i + 1] = im.data[i + 2] = 236, im.data[i + 3] = v * 17;
    }
  });
  g.putImageData(im, 0, 0);
  c.style.cssText = `width: ${size}px; height: ${size}px; display: block; margin: auto`;
  return c;
}


// ---------- The round board (1B): an item inside the glass — its box less its round corners within the circle ----------
// (shade_watch.h qs_inside: the same); an arc lies along the glass itself
const R0 = CX - 4;
const corners = (it) => { const k = Math.min(it.w, it.h) * 0.3; return [[it.x + k, it.y + k], [it.x + it.w - k, it.y + k], [it.x + k, it.y + it.h - k], [it.x + it.w - k, it.y + it.h - k]]; };
export const inGlass = (it) => it.look === 'arc' || corners(it).every(([x, y]) => Math.hypot(x - CX, y - CX) <= R0 + 0.5);
// Pulled in towards the middle by what sticks out (a move on the round board)
export function intoGlass(it) {
  if (!ROUND || it.look === 'arc') return it;
  let { x, y } = it;
  for (let n = 0; n < 3; n++) {
    let far = 0, fx = 0, fy = 0;
    for (const [cx, cy] of corners({ ...it, x, y })) { const d = Math.hypot(cx - CX, cy - CX); if (d > far) far = d, fx = cx - CX, fy = cy - CX; }
    if (far <= R0) break;
    const pull = (far - R0) / far;
    x -= fx * pull, y -= fy * pull;
  }
  return { ...it, x: Math.round(x), y: Math.round(y) };
}
