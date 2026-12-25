// engine.js — the board's own code in the page: firmware/PopkaWatch built for the browser (engine/build.sh).
//
// What a screen shows is what the board would show, pixel for pixel: the same face.h, the same lib/Halo drawing,
// frames made only where something changed, into a copy of the panel's memory, 60 times a second. The page hands it
// the screens (studio_set) and the fonts and icons their layers need — made by studio.py with tools/halo_assets.py,
// exactly as for the board, and loaded once per size (studio_font, studio_icons).
//
// The map has one copy of the engine per screen, pinned to it (studio_pin: the screen at rest, as the navigation shows
// it when its transition is over) — and a screen with pages (the Weather screen's cities) one per page (studio_page). Try has one more, not pinned: it runs the sketch as the board does — the face, a tap
// on a layer with a link, HaloWatch's transition, back with a swipe up from the bottom edge; the gallery (a swipe up on
// the face), its cards, the Android 16 transition, back with a swipe from the left edge.
import { BOARD, WAY, TW, TH, ROUND, WATCH, lacks } from './screen.js';
import WORDS_RU from './words-ru.json' with { type: 'json' };
import { SHADE_OWN, shadeLines, pagesOf, editPage } from './shade.js';
import { pieceNumbers, engineHas } from './pieces.js';
import { state, isDeck, ofFace, MAP_LOOKS, MAP_THEMES, MAP_ZOOMS, MAP_PARTS, mapPartsText, KIND_INDEX, FX, KINDS, ICONS, TAPS, RADIO_LINKED, WFACE_PARTS, wfaceNumbers, wfaceFonts, fnOf, timeOf, zoneShift, citiesOf, weatherOf, CLOCK_LOOKS, clockLook, WXLOOKS, swipeSide, AGENT_MOODS, galLook, wxLook, PAGED, morphNumbers, flowNumbers, shiftNumbers, FLOW_PARTS, VACUUM_PARTS, VACUUM_ORDERS, vpartOf, vpartFontScale, talkNumbers, kpartNumber, tpartFonts, tpartFontScale, tpartNumbers, langBits } from './state.js';

const PERIOD = 1000 / 60;
// Pictures put on the page since it opened (all copies): the overlay draws again only after one (a layer's box may have
// moved) or a change of its own (stage.js: drawOverlay)
export let paints = 0;
const SPARKLES = { off: 0, around: 1, screen: 2 };  // what is around a pixel art picture (pixelart.h: p2)

// ---------- Fonts and icons from studio.py, shared by all copies ----------
const blobs = new Map();  // key -> Promise<Uint8Array>
function fetchBlob(kind, key, body) {
  if (!blobs.has(key)) {
    blobs.set(key, fetch(`/api/${kind}`, { method: 'POST', body: JSON.stringify(body) })
      .then((r) => (r.ok ? r.arrayBuffer() : Promise.reject(Object.assign(new Error(`${kind}: ${r.status}`), { status: r.status }))))
      .then((b) => new Uint8Array(b))
      .catch((e) => { blobs.delete(key); throw e; }));
  }
  return blobs.get(key);
}
// A layer's font (null — it has none: the icon, the dots, the Steps chart — its letters are the board's own) and icons
// (the face's pill, the big icon, the hourly pill's)
const PILLS = new Set(['weather', 'hourly', 'steps']), WX_ICONS = new Set(['weather', 'wxicon', 'hourly']);
const NO_FONT = new Set(['kpart', 'wxicon', 'dots', 'parrot', 'stchart', 'stepring', 'batring', 'dotclock', 'rline', 'fpart', 'presence', 'agent']);  // (Dot flow's parts: its fonts; the Agent has no font)
NO_FONT.add('gpsmap'), NO_FONT.add('mpart');  // (the GPS map: its own fonts)
NO_FONT.add('piece');  // (a piece of development/: its fonts are in the engine with it)
// A clock of sclock.h: font n of its look (studio.py SC_LOOKS), at its size
const scKey = (l, n) => (clockLook(l)[4] > n ? `font${n + 1}|sclock|${l.look}|${l.scale}` : null);
// Timer's part: its fonts at its size (none at 100 %: the engine's own, scaled)
const tpKey = (l, n) => (tpartFonts(l) >= n && Math.abs(tpartFontScale(l) - 1) > 0.004 ? `font${n > 1 ? 2 : ''}|tpart|${l.part}|${tpartFontScale(l)}` : null);
// A watch face's part with letters: its fonts at its size (studio.py WFACE_FONTS)
const wfKey = (l, n) => (wfaceFonts(l) >= n ? `font${n > 1 ? 2 : ''}|wface|${l.part}|${l.scale}` : null);
export const fontKey = (l) => (l.type === 'wface' ? wfKey(l, 1) : l.type === 'tpart' ? tpKey(l, 1) : l.type === 'vpart' ? (vpartOf(l)[3] ? `font|vpart|${l.part}|${vpartFontScale(l)}` : null) : l.type === 'sclock' ? scKey(l, 0) : l.type === 'morph' ? 'font|morph' : l.type === 'flow' ? 'font|flow' : l.type === 'shift' ? 'font|shift' : NO_FONT.has(l.type) || KINDS[l.type].fixed ? null
  : PILLS.has(l.type) ? `font|${l.type}|${l.scale}` : `font|${l.type}|${l.size}|${l.weight}|${l.width}`);
const WXW_SMALL = new Set(['wxdigits', 'wxcurve', 'wxbaro', 'wxwear', 'wxbuddy', 'wxweek']);  // (the weather widgets' small words)
const font2Key = (l) => (l.type === 'wface' ? wfKey(l, 2) : l.type === 'tpart' ? tpKey(l, 2) : l.type === 'vpart' ? (/^room/.test(l.part) ? `font2|vpart|${l.part}|${vpartFontScale(l)}` : null) : l.type === 'sclock' ? scKey(l, 1) : l.type === 'morph' ? 'font2|morph' : l.type === 'flow' ? 'font2|flow' : l.type === 'shift' ? 'font2|shift' : l.type === 'steps' ? `font2|steps|${l.scale}`  // the Steps pill's shoe, the info line's; Dot morph's digits
  : WXW_SMALL.has(l.type) ? `font2|${l.type}|${l.size2}`
  : l.type === 'rname' ? `font2|rname|${l.size}|${l.weight}|${l.width}`  // (the Radio's long name: smaller, in three lines)
  : l.type === 'infoline' && l.format === 'icons' ? `font2|infoline|${l.size}`
  : !ROUND && (l.type === 'weekarc' || l.type === 'forecast') ? `font2|${l.type}|${l.size}` : null);
const iconsKey = (l) => ((WX_ICONS.has(l.type) && (ROUND || WATCH || l.type !== 'hourly')) || l.type === 'forecast' || ['wxcurve', 'wxweek'].includes(l.type) ? `icons|${l.type}|${l.scale}` : l.type === 'wxwear' ? `icons|wxwear|${l.scale}|${l.look}`
  : l.type === 'infoline' && l.format === 'icons' ? `icons|infoline|${l.size}` : null);
// What a layer's p2 and p3 are (studio.py writes the same into layers.h)
const CURVE_I = ['weekday', 'shortdate', 'daymonth', 'weather', 'steps', 'datesteps', 'battery', 'city'], INFO_I = ['words', 'short', 'icons'];
const DEV_I = ['cpu', 'mem', 'bat', 'temp', 'snd', 'mot'];  // About (device.h: DV_CPU …)
const TALK_PARTS = ['q0', 'q1', 'q2', 'q3', 'q4', 'a', 'ag'];  // the Agent's fonts (studio.py TALK_PARTS)
const P2 = { curve: (l) => CURVE_I.indexOf(l.what), stepring: (l) => l.radius, infoline: (l) => INFO_I.indexOf(l.format), card: (l) => (l.live ? 1 : 0),
  devcard: (l) => DEV_I.indexOf(l.what), device: (l) => DEV_I.indexOf(l.what),
  shade: (l) => Math.max(0, ['full', 'dual', 'corner', 'strip', 'wear'].indexOf(l.look)),  // (shade_rect.h: its look; the round board's one — shade_round.h)
  sclock: (l) => Math.max(0, CLOCK_LOOKS.findIndex(([k]) => k === l.look)),  // (sclock.h: its look)
  fpart: (l) => Math.max(0, FLOW_PARTS.findIndex(([k]) => k === l.part)),  // (Dot flow's part: which — flow.h FPT_*)
  rname: (l) => l.span2 ?? l.span ?? 0,  // (the station's top line: its width)
  rbtn: (l) => (l.what === 'volume' ? 1 : 0), rrays: (l) => Math.max(0, ['both', 'left', 'right'].indexOf(l.sides)),  // (radio.h)
  wxdigits: (l) => (l.lines === false ? 1 : 0), wxpixel: (l) => (l.clock === false ? 0 : 1),  // (wxwidgets.h)
  wface: (l) => Math.max(0, WFACE_PARTS.findIndex(([k]) => k === l.part)),  // (wface.h: which part)
  presence: (l) => Math.max(0, ['list', 'rails', 'table'].indexOf(l.look)),  // (presence.h: its look)
  agent: (l) => (l.look === 'orb' ? 1 : 0),  // (agent.h: its look)
  vacuum: (l) => (l.look === 'popka' ? 0 : 1),  // (vacuum.h: its look)
  vpart: (l) => Math.max(0, VACUUM_PARTS.findIndex(([k]) => k === l.part)),
  kpart: (l) => kpartNumber(l) };  // (the Agent's part: which + 256 hidden — talk.h TKP_*)  // (Vacuum's part: which — vacuum.h VP_*)
P2.gpsmap = (l) => Math.max(0, MAP_ZOOMS.findIndex(([z]) => z === l.zoom));  // (gpsmap.h: the zoom)
P2.mpart = (l) => Math.max(0, MAP_PARTS.findIndex(([k]) => k === l.part));  // (the map's part: which — gpsmap.h GMP_*)
const P3 = { vacuum: (l) => Math.max(0, VACUUM_ORDERS.indexOf(l.order)), presence: (l) => (l.demo === false ? 0 : 1), curve: (l) => l.angle, weekarc: (l) => l.angle ?? 0, forecast: (l) => l.angle ?? 0,
  agent: (l) => (l.mood === 'all' ? 12 : Math.max(0, (AGENT_MOODS[l.look] || []).findIndex(([m]) => m === l.mood))) };  // (agent.h: its mood, 12 — all in turn)
P3.gpsmap = (l) => (l.pace === 'fast' ? 3 : 1) + 10 * Math.max(0, MAP_LOOKS.indexOf(l.look))  // (gpsmap.h: the car's pace, the look, each look's theme)
  + MAP_LOOKS.reduce((n, k, i) => n + Math.max(0, MAP_THEMES.findIndex(([t]) => t === l[`th_${k}`])) * 100 * 10 ** i, 0);
P2.mappick = (l) => (l.pick === 'theme' ? 1 : 0);  // (mappick.h)
NO_FONT.add('mappick'), NO_FONT.add('facepick');
for (const k of Object.keys(WXLOOKS)) P3[k] = (l) => Math.max(0, WXLOOKS[k].findIndex(([v]) => v === l.look));  // (wxwidgets.h: the layout)

// Watch faces (facepick.h): the deck's list — a line a face: its screen, its number in the project (FNV-1a), its name on
// the glass. The home's own face is the first; one of the picked that is the same as it — not twice. studio.py face_deck
// writes the same for the board
const faceLook = (s) => JSON.stringify(s.layers.filter((l) => ofFace(l) && !l.hidden).map((l) => [l.type, fontKey(l), font2Key(l),
  Object.entries(l).filter(([k, v]) => v !== undefined && !['id', 'name', 'tap', 'hidden'].includes(k)).sort(([a], [b]) => (a < b ? -1 : 1))]));
const faceNumber = (id) => [...new TextEncoder().encode(id)].reduce((n, b) => Math.imul(n ^ b, 16777619) >>> 0, 2166136261).toString(16);
const faceWord = (name) => {  // (what the deck's font has, 39 bytes at most)
  let out = '', n = 0;
  for (const c of [...name].filter((q) => (q >= ' ' && q <= '~') || (q >= '\u0400' && q <= '\u04ff') || q === 'é').join('').trim()) {
    if ((n += c > '~' ? 2 : 1) > 39) break;
    out += c;
  }
  return out || 'Face';
};
function faceList(screens, deck, say) {
  const own = screens[0].layers.some((l) => ofFace(l) && !l.hidden) && faceLook(screens[0]);
  const twin = own && screens.find((s, i) => i && s.wf && faceLook(s) === own);
  return screens.flatMap((s, i) => ((i && !s.wf) || s === twin ? []
    : [`${i} ${faceNumber(s.id)} ${faceWord(say(i ? s.name : twin?.name || deck.subtitle || s.name))}`])).join('\n');
}

// The network the board's Wi-Fi joins (studio.py: the one picked in the Wi-Fi window) — for the quick settings panel's
// Wi-Fi tile; asked once, and again when Wi-Fi is switched on
let wifiNet = '', wifiAsked = false;
function askWifiNet() {
  wifiAsked = true;
  fetch('/api/wifi').then((r) => r.json()).then((j) => {
    wifiNet = String(j.current || '').replace(/[^ -~]/g, '').slice(0, 32);
    for (const e of engines) e.wf = null;  // (sent again with the next sync)
  }).catch(() => {});
}

// The engine's code, compiled once for all copies (shared promise prevents concurrent callers seeing wasmModule == null)
let factory = null, wasmModule = null, codeReady = null;
async function getCode(first) {
  const v = Date.now() + (first ? '&start=1' : '');  // (start: the engine there is, at once, even if a piece has changed since)
  const at = `${BOARD.engine}/`, has = fetch(`${at}pieces.json?v=${v}`).then((r) => (r.ok ? r.json() : {})).catch(() => ({}));
  const [mod, wasm, j] = await Promise.all([import(`../${at}PopkaWatch.js?v=${v}`), WebAssembly.compileStreaming(fetch(`${at}PopkaWatch.wasm?v=${v}`)), has]);
  factory = mod.default;
  wasmModule = wasm;
  engineHas(j);  // (the pieces of development/ it was built with)
}
function loadCode() {
  codeReady ??= getCode(true);
  return codeReady;
}
// The code anew (a piece of development/ changed: main.js): studio.py builds it when it is asked for; until it is here
// and compiled the old one goes on. Then every copy begins again with it, its screens as they were
export async function renewCode() {
  await getCode(false);
  for (const e of [...engines]) await e.again();
}

// The palette's pictures' weather (Engine.demo): made up, the same in every picture, no digit 1 in it (the user's word,
// 2 Dec 2026: such numbers are easy to lay out) — from the made-up moment's hour on
const DEMO_HK = [0, 1, 1, 0, 2, 0], DEMO_HT = [6, 6, 7, 8, 8, 9, 8, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 3, 4, 5, 6, 6, 7];
const demoWeather = (t) => ({ now: 6, feels: 3, hi: 8, lo: 2, k: 0, t0: Math.floor(t / 3600) * 3600,
  hk: DEMO_HT.map((_, i) => DEMO_HK[i % 6]), ht: DEMO_HT, p: 998, hp: DEMO_HT.map(() => 998), s: 0, hs: 0,
  dk: [0, 1, 2, 3, 0, 1, 0], dhi: [8, 9, 7, 6, 8, 9, 7], dlo: [2, 3, 2, 0, 3, 4, 2], ds: 0 });

// A copy of the board's code in the page, whatever it draws: its frames, its picture, the finger, a line as typed into the
// board's cable. Engine, below — PopkaWatch with a project in it; a whole screen of development/ — its own (whole.js)
export class Copy {
  constructor(canvas, w, h) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.w = w, this.h = h;
    this.M = null;       // its code, started (begin)
    this.shown = true;   // its screen can be seen: off — no frames, its last picture stays
  }

  begin(M) {
    this.M = M;
    this.rgba = M._web_rgba();
    this.dirty = M._web_dirty();
    this.next = performance.now();
  }

  // One engine frame per 60 Hz period, whatever the monitor's rate. A display frame up to 2 ms early is taken as on
  // time: one tick, and the next one a period later (counted as 0 ticks it ran a tick anyway without moving the next
  // one: at 120 Hz every display frame then ran a tick — the animations twice as fast)
  frame(t) {
    if (!this.M || !this.shown || t < this.next - 2) return;
    let ticks = Math.max(1, 1 + Math.floor((t - this.next) / PERIOD));
    if (ticks > 4) this.next = t, ticks = 1;  // the tab was asleep: carry on from now
    this.next += ticks * PERIOD;
    if (this.M._web_frame(t, ticks)) this.paint();
  }

  // Only what changed goes to the canvas (the engine's last changed area: web_dirty); the picture over the engine's
  // memory is made once (again if the memory grew)
  paint(all = false) {
    const buf = this.M.HEAPU8.buffer;
    if (this.imgOf !== buf) this.imgOf = buf, this.img = new ImageData(new Uint8ClampedArray(buf, this.rgba, this.w * this.h * 4), this.w, this.h);
    const d = new Int32Array(buf, this.dirty, 4);
    if (all) return this.ctx.putImageData(this.img, 0, 0);
    if (d[2] >= d[0]) this.ctx.putImageData(this.img, 0, 0, d[0], d[1], d[2] - d[0] + 1, d[3] - d[1] + 1);
  }

  // The finger: t — when it was there (an event's timeStamp; anything odd — now)
  touch(down, x, y, t) {
    const now = performance.now();
    if (!(t > now - 500 && t <= now + 1)) t = now;
    if (this.M) this.M._web_touch(down ? 1 : 0, x, y, t);
  }

  command(line) {
    const p = this.M.stringToNewUTF8(line);
    this.M._web_command(p);
    this.M._free(p);
  }
}

export class Engine extends Copy {
  // pin: the screen index this copy shows at rest (the map), -1 — the whole sketch (Try); page — its page
  constructor(canvas, pin, page = 0) {
    super(canvas, TW, TH);
    this.pin = pin;
    this.page = page;
    this.slots = new Map();    // font / icons key -> slot in this copy
    this.applied = new Map();  // layer id -> {font, icons}: what it shows now (kept while a new size loads)
    this.loading = 0;
    this.last = '';
    this.onAssets = null;
    this.log = [];
    this.stale = false;  // the project changed while it was off (shown: stage.showEngines)
    this.demo = false;   // the palette's pictures (previews.js): a made-up moment and numbers, none with the digit 1
  }

  async start() {
    await loadCode();
    const print = (s) => { this.log.push(s); if (this.log.length > 300) this.log.shift(); };
    this.begin(await factory({
      print, printErr: print,
      instantiateWasm: (imports, done) => {
        WebAssembly.instantiate(wasmModule, imports).then((inst) => done(inst, wasmModule));
        return {};
      },
    }));
    const M = this.M;
    if (this.pin >= 0) M._studio_pin(this.pin), M._studio_page(this.page);
    const n = Math.max(...Object.values(KIND_INDEX)) + 1, b = new Float32Array(M.HEAPF32.buffer, M._studio_bases(), n * 2);  // (by the last kind's number: a public copy has gaps)
    this.bases = Array.from({ length: n }, (_, k) => [b[k * 2], b[k * 2 + 1]]);  // HaloWatch's place of each kind
    if (this.demo) this.demoT = M._studio_demo(), this.command('steps 6280');
    return this;
  }

  // The same copy with the new code (renewCode): its fonts and all it was told — told again
  async again() {
    this.M = null;  // (no frames; its last picture stays till the first new one)
    this.slots.clear(), this.applied.clear();
    for (const k of ['imgOf', 'side', 'main', 'wx', 'wf', 'qs', 'qshow', 'qsShown', 'clk', 'fn', 'lang']) this[k] = undefined;
    this.last = '';
    await this.start();
    this.sync(state.project?.screens || []);
  }

  paint(all = false) {
    paints++;
    super.paint(all);
  }

  // Seen or not (stage.showEngines: Edit — the screen being edited, Try — Try's copy, Map — the screens in the window).
  // Off: no frames, its last picture stays; seen again — the project as it is now, and it carries on (its animations
  // from where they were: frame() starts from now)
  show(on) {
    if (on === this.shown) return;
    this.shown = on;
    if (on && this.stale) this.stale = false, this.sync(state.project?.screens || []);
  }

  // Its picture now, seen or not (the project's picture for the start window): the project, a frame, all of it
  drawNow() {
    if (!this.M) return;
    if (this.stale) this.stale = false, this.sync(state.project?.screens || []);
    this.M._web_frame(performance.now(), 1);
    this.paint(true);
  }

  base(layer) {
    return this.bases[KIND_INDEX[layer.type]];
  }

  // HaloWatch's place of each layer of screen s (what its dx, dy are counted from): [x, y] or null — not drawn yet
  places(s, n) {
    if (!this.M) return [];
    const f = new Float32Array(this.M.HEAPF32.buffer, this.M._studio_places(s), n * 2);
    const out = [];
    for (let i = 0; i < n; i++) out.push(Number.isFinite(f[i * 2]) && Number.isFinite(f[i * 2 + 1]) ? [f[i * 2], f[i * 2 + 1]] : null);
    return out;
  }

  // How far from the screen's middle each radial layer of screen s reaches (curved text, rings, the week, the forecast;
  // its dx, dy left out): [inner, outer] or null
  radii(s, n) {
    if (!this.M) return [];
    const f = new Float32Array(this.M.HEAPF32.buffer, this.M._studio_radii(s), n * 2);
    const out = [];
    for (let i = 0; i < n; i++) out.push(Number.isFinite(f[i * 2 + 1]) ? [f[i * 2], f[i * 2 + 1]] : null);
    return out;
  }

  // Where each layer of screen s was drawn in the last frame: [x0, y0, x1, y1] or null
  boxes(s, n) {
    if (!this.M) return [];
    const f = new Float32Array(this.M.HEAPF32.buffer, this.M._studio_boxes(s), n * 4);
    const out = [];
    for (let i = 0; i < n; i++) out.push(f[i * 4 + 2] < f[i * 4] ? null : [f[i * 4], f[i * 4 + 1], f[i * 4 + 2], f[i * 4 + 3]]);
    return out;
  }

  // The city of page p (weather.h)
  city(p) {
    return this.M ? this.M.UTF8ToString(this.M._studio_city(p)) : '';
  }

  // Try: which of Timer's pages the watch shows (state.js TIMER_PAGES; -1 — none)
  timerView() {
    return this.M && this.M._studio_timer_view ? this.M._studio_timer_view() : -1;
  }

  // The screen on top in Try: its index, -1 — the face, -2 — a stub (a card without a link: stubName — its title)
  openScreen() {
    return this.M ? this.M._studio_open() : -1;
  }
  stubName() {
    return this.M ? this.M.UTF8ToString(this.M._studio_stub()) : '';
  }
  // Watch faces: the screen whose face is on the home now (0 — the home's own)
  faceOn() {
    return (this.M && this.M._studio_face?.()) || 0;
  }

  // Try: as a tap on layer i of screen s (on top now), and the frames after it at once — the transition played out of
  // sight; ms of animation time (the page's clock stays: the finger is not touched)
  tap(s, i) {
    if (this.M) this.M._studio_tap(s, i);
  }
  skip(ms) {
    if (!this.M) return;
    const now = performance.now();
    for (let t = 0; t < ms; t += 2 * PERIOD) this.M._web_frame(now, 2);
    this.paint(true);  // (many frames: all of it)
    this.next = performance.now();
  }

  // A pinned copy: its screen's list scrolled to show layer i (-1 — the top)
  scroll(s, i) {
    if (this.M) this.M._studio_scroll(s, i);
  }

  get busy() {
    return this.loading > 0;
  }

  // A font or icons into this copy: from the shared blob, once per key
  slot(kind, key, body) {
    if (this.slots.has(key)) return this.slots.get(key);
    this.slots.set(key, undefined);
    this.loading++;
    fetchBlob(kind, key, body).then((bytes) => {
      const ptr = this.M._malloc(bytes.length);
      if (!ptr) throw new Error('wasm malloc failed');
      this.M.HEAPU8.set(bytes, ptr);
      const slot = kind === 'font' ? this.M._studio_font(ptr, bytes.length) : this.M._studio_icons(ptr, bytes.length);
      this.M._free(ptr);
      this.slots.set(key, slot);
    }).catch((e) => {  // never asked again at once: onAssets() would ask in a loop (issue #16: 15,000 requests in 10 s)
      console.error(e);
      this.slots.set(key, -1);
      // refused (4xx: no such font) or the engine's own error — for good; the studio failing (5xx) or not there — in 3 s
      const forGood = (e.status >= 400 && e.status < 500) || e instanceof WebAssembly.RuntimeError || e instanceof RangeError;
      if (!forGood) setTimeout(() => { if (this.slots.get(key) === -1) this.slots.delete(key); if (this.onAssets) this.onAssets(); }, 3000);
    })
      .finally(() => { this.loading--; if (this.onAssets) this.onAssets(); });
    return undefined;
  }

  // The project to this copy. A pinned copy loads fonts only for its own screen (the others are not drawn). A font
  // that is not here yet is asked for; until it comes the layer keeps showing the one it had (no blinking while a size
  // is dragged)
  sync(screens) {
    if (!this.M) return;
    if (!this.shown) return void (this.stale = true);  // (off: when it is seen again)
    const index = new Map(screens.map((s, i) => [s.id, i]));
    const main = index.get(state.project?.main) ?? -1;  // the gallery
    // (the studio's own words in Russian where the layer speaks it — words-ru.json, studio.py localize)
    const projRu = !!fnOf('lang').on, ruOf = (l) => l.words === 'ru' || (l.words !== 'en' && projRu);
    const say = (w, ru) => (ru && typeof w === 'string' && Object.hasOwn(WORDS_RU, w) && w !== '_' ? WORDS_RU[w] : w);
    // Watch faces: a pinned copy gets the deck's faces only where they are drawn — on the deck; a face's own copy gets
    // nothing else (a change goes to every copy that is seen: twenty faces in each would cost)
    const deck = screens.findIndex(isDeck), here = screens[this.pin];
    const all = screens.map((s, si) => ({ n: say(s.name, projRu), l: (deck >= 0 && here && si !== this.pin && (here.wf || (s.wf && this.pin !== deck)) ? [] : s.layers).map((l) => {
      const mine = this.pin < 0 || this.pin === si || (this.pin === deck && (!si || !!s.wf));
      const was = this.applied.get(l.id) || { font: -1, icons: -1, font2: -1, font3: -1, font4: -1 };
      let font = -1, icons = -1, font2 = -1, font3 = -1, font4 = -1, tf = [];
      if (mine) {
        if (fontKey(l)) {
          font = this.slot('font', fontKey(l), { type: l.type, vpart: l.part, wshow: l.wshow, fscale: l.type === 'vpart' ? vpartFontScale(l) : l.type === 'tpart' ? tpartFontScale(l) : undefined, size: l.size, weight: l.weight, width: l.width, scale: l.scale, look: l.look, board: BOARD.id, way: WAY });
          if (font === undefined) font = was.font;
        }
        if (l.type === 'morph') {  // (Dot watch face's icons: its third font)
          font3 = this.slot('font', 'font3|morph', { type: 'morph', part: 'font3', board: BOARD.id, way: WAY });
          if (font3 === undefined) font3 = was.font3;
        }
        if (l.type === 'shift') {  // (Liquid's and Focus' icons: Dot flow's)
          font3 = this.slot('font', 'font3|shift', { type: 'shift', part: 'font3', board: BOARD.id, way: WAY });
          if (font3 === undefined) font3 = was.font3;
        }
        if (l.type === 'flow') {  // (Dot flow's icons, Minimal's thin digits)
          font3 = this.slot('font', 'font3|flow', { type: 'flow', part: 'font3', board: BOARD.id, way: WAY });
          if (font3 === undefined) font3 = was.font3;
          font4 = this.slot('font', 'font4|flow', { type: 'flow', part: 'font4', board: BOARD.id, way: WAY });
          if (font4 === undefined) font4 = was.font4;
        }
        if (l.type === 'sclock') {  // (a clock's third and fourth fonts)
          if (scKey(l, 2)) font3 = this.slot('font', scKey(l, 2), { type: l.type, scale: l.scale, look: l.look, part: 'font3', board: BOARD.id, way: WAY });
          if (font3 === undefined) font3 = was.font3;
          if (scKey(l, 3)) font4 = this.slot('font', scKey(l, 3), { type: l.type, scale: l.scale, look: l.look, part: 'font4', board: BOARD.id, way: WAY });
          if (font4 === undefined) font4 = was.font4;
        }
        if (iconsKey(l)) {
          icons = this.slot('icons', iconsKey(l), { type: l.type, scale: l.scale, size: l.size, format: l.format, look: l.look, board: BOARD.id, way: WAY });
          if (icons === undefined) icons = was.icons;
        }
        if (font2Key(l)) {
          font2 = this.slot('font', font2Key(l), { type: l.type, vpart: l.part, wshow: l.wshow, fscale: l.type === 'vpart' ? vpartFontScale(l) : l.type === 'tpart' ? tpartFontScale(l) : undefined, scale: l.scale, size: l.size, size2: l.size2, weight: l.weight, width: l.width, format: l.format, look: l.look, part: 'icon', board: BOARD.id, way: WAY });
          if (font2 === undefined) font2 = was.font2;
        }
        if (l.type === 'talk') {  // (the Agent: the question in five weights, the answer, its flash — at its sizes)
          const was7 = this.applied.get(l.id)?.tf || [];
          tf = TALK_PARTS.map((part, k) => {
            const size = k < 5 ? l.tk_qsize ?? 31 : l.tk_asize ?? 26;
            if (size === (k < 5 ? 31 : 26)) return -1;  // (the engine's own: built in at these sizes)
            const f = this.slot('font', `font|talk|${part}|${size}`, { type: 'talk', part, tk_qsize: l.tk_qsize ?? 31, tk_asize: l.tk_asize ?? 26, board: BOARD.id, way: WAY });
            return f === undefined ? was7[k] ?? -1 : f;
          });
        }
        this.applied.set(l.id, { font, icons, font2, font3, font4, tf });
      }
      // Links (as studio.py writes them): from the face's layers and the gallery's cards and button; not to the face,
      // the gallery or the layer's own screen
      let to = ((si === 0 || s.wf) && !KINDS[l.type].fixed) || TAPS.has(l.type) || RADIO_LINKED.has(l.type) || l.type === 'display' ? (l.tap ? index.get(l.tap.to) ?? -1 : -1) : -1;
      if (to === 0 || to === main || to === si) to = -1;
      return {
        kind: KIND_INDEX[l.type], dx: Math.fround(l.dx), dy: Math.fround(l.dy), k: Math.fround(l.scale ?? 1),
        c: parseInt((l.color || '#000000').slice(1), 16), c2: parseInt((l.color2 || '#000000').slice(1), 16), sp: l.spacing ?? 0,
        font, icons, font2, font3, font4, c3: parseInt((l.color3 || '#000000').slice(1), 16),
        tap: to > 0 ? to : -1, fx: FX[l.tap?.fx]?.index ?? 1, p: Math.fround(l.goal ?? l.count ?? l.radius ?? l.angle ?? l.gap ?? l.span ?? 0), hidden: !!l.hidden,
        p2: Math.fround(P2[l.type] ? P2[l.type](l) : l.twinkle ?? SPARKLES[l.sparkles] ?? ((l.type === 'steps' || l.type === 'weather') && l.pill === false ? 1 : 0)),
        p3: Math.fround(l.type === 'card' ? galLook(s) : PAGED.has(l.type) ? wxLook(s) : P3[l.type] ? P3[l.type](l) : l.meteors ?? l.rainbow ?? 0),  // (a card: its gallery's look)
        t: say(l.text ?? '', ruOf(l)), u: say(l.subtitle ?? '', ruOf(l)), i: l.icon && ICONS[l.icon] ? String.fromCodePoint(ICONS[l.icon]) : '',
        ...(l.type === 'wface' ? wfaceNumbers(l) : {}),  // (a watch face's part: what of it is shown — studio.py wface_numbers)
        ...(l.type === 'morph' ? morphNumbers(l) : {}),  // (Dot morph: its own numbers — studio.py layer_numbers)
        ...(l.type === 'flow' ? flowNumbers(l) : {}),  // (Dot flow's)
        ...(l.type === 'shift' ? shiftNumbers(l) : {}),  // (Liquid's and Focus')
        ...(l.type === 'talk' ? { ...talkNumbers(l), tf } : {}),
        ...(l.type === 'gpsmap' ? {  // (the GPS map: what its parts say, each one's letters at their size — gpsmap.h set_parts; the part picked)
          mp: mapPartsText(s, (part, look, scale, n) => (mine ? this.slot('font', `font${n}|mpart|${part}|${look}|${scale}`, { type: 'mpart', part, look, scale, n }) : undefined) ?? -1),
          mps: state.mode === 'edit' && state.sel?.type === 'layer' ? MAP_PARTS.findIndex(([k]) => k === s.layers.find((q) => q.type === 'mpart' && q.id === state.sel.id)?.part) : -1,
        } : {}),
        ...(l.type === 'piece' ? pieceNumbers(l) : {}),  // (a piece: which, its fields — js/pieces.js)
        ...(l.type === 'facepick' ? { fl: faceList(screens, l, (w) => say(w, projRu)) } : {}),  // (the deck: its faces)
        ...(l.type === 'tpart' ? tpartNumbers(l) : {}),  // (Timer's part: which, its stretch, its corners — timer.h)  // (the Agent's: its margins; its seven fonts — talk.h tk_f)
      };
    }) }));
    // The words' language (lang.h): before the layers — a change makes them all anew, in it
    const lang = langBits(state.project);
    if (lang !== this.lang && this.M._studio_lang) {
      this.lang = lang, this.last = null;
      const p = this.M.stringToNewUTF8(lang);
      this.M._studio_lang(p);
      this.M._free(p);
    }
    const json = JSON.stringify(all);
    if (json !== this.last) {
      this.last = json;
      const p = this.M.stringToNewUTF8(json);
      this.M._studio_set(p);
      this.M._free(p);
    }
    const side = swipeSide();  // the project's swipes: up, or sideways (lib/Halo's halo_nav_side)
    if (side !== this.side) this.side = side, this.M._studio_side(side);
    if (main !== this.main) this.main = main, this.M._studio_main(main);  // after the screens: it must be one of them
    // The weather (every copy): the cities — its pages — and their numbers from studio.py ("--" until they come)
    const wx = JSON.stringify({ c: citiesOf().map((c, k) => ({ n: c.name, ...(this.demo ? demoWeather(this.demoT) : weatherOf(k)) })) });
    if (wx !== this.wx) {
      this.wx = wx;
      const p = this.M.stringToNewUTF8(wx);
      this.M._studio_weather(p);
      this.M._free(p);
    }
    // The quick settings panel's Wi-Fi (shade_rect.h, shade_round.h): this project's Wi-Fi and its network, as its board shows it
    const wifiOn = !!fnOf('wifi').on;
    if (wifiOn && !wifiAsked) askWifiNet();
    if (!wifiOn) wifiAsked = false;  // (switched on again: the network asked anew)
    const wf = wifiOn ? `on ${wifiNet}` : 'off';
    if (wf !== this.wf) this.wf = wf, this.command('shade wifi ' + wf);
    // The watch's own quick settings panel (shade_watch.h): its lines, the whole panel when anything in it changes (the
    // first shade among these screens — the home's; a preview's own); not edited yet — the firmware's today's panel
    if (SHADE_OWN) {
      const sh = screens.map((s) => s.layers.find((l) => l.type === 'shade')).find(Boolean);
      const ql = sh?.items ? shadeLines(sh, screens, !!fnOf('lang').on) : ['default'];
      const q = ql.join('\n');
      if (q !== this.qs) this.qs = q, ql.forEach((x) => this.command('qs ' + x));
      // the page shown: the one being edited (a preview — its main one)
      const pages = sh ? pagesOf(sh) : [], show = Math.max(0, pages.findIndex((p) => p.id === (sh === screens[0]?.layers.find((l) => l.type === 'shade') && sh.id !== 'qsp' ? editPage(sh) : 'main')));
      if (show !== this.qshow || q !== this.qsShown) this.qshow = show, this.qsShown = q, this.command('qs show ' + show);
    }
    // The time (every copy: the clocks on the map too): 12 or 24 hours, the picked zone's wall clock
    const tm = timeOf(), clk = [tm.h24 ? 1 : 0, zoneShift(tm.zone)];
    if (clk.join() !== this.clk) this.clk = clk.join(), this.M._studio_clock(...clk);
    // The Functions (power.h): off — Always On never, a button nothing. Every copy: a pinned one stands still (no
    // power_tick there), but the quick settings panel shows Always On's state (shade_rect.h)
    {
      const a = fnOf('aod'), b = fnOf('boot'), p = fnOf('pwr'), act = (f) => (!f.on ? 0 : { off: 1, lock: 2, aod: 3 }[f.act] ?? 1);
      const steps = state.project.screens.some((s) => s.layers.some((l) => l.type === 'steps'));  // (the sensor is the pedometer's)
      const raise = a.raise && !steps && !lacks('raise');
      const fn = [a.on ? 1 : 0, a.idle, a.bright, act(b), lacks('pwr') ? 0 : act(p), a.tap ? 1 : 0, raise ? 1 : 0, a.btn || !(a.tap || raise) ? 1 : 0, a.home ? 1 : 0,
        a.shift === false || lacks('burnin') ? 0 : 1];
      if (fn.join() !== this.fn) this.fn = fn.join(), this.M._studio_fn(...fn);
    }
  }
}

// All copies on one display clock
export const engines = new Set();
let running = false;
export function runAll(after, before) {
  if (running) return;
  running = true;
  const loop = (t) => {
    requestAnimationFrame(loop);
    if (before) before(t);  // (which copies are seen)
    for (const e of engines) e.frame(t);
    if (after) after(t);
  };
  requestAnimationFrame(loop);
}
