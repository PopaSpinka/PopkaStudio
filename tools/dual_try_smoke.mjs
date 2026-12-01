// Smoke: load amoled206 WASM, register Left+Right galleries, swipe both ways, check studio_open.
import { createRequire } from 'node:module';
import { pathToFileURL } from 'node:url';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(__dirname, '..');
const engDir = path.join(root, 'studio/web/build/amoled206');

const createHalo = (await import(pathToFileURL(path.join(engDir, 'PopkaWatch.js')).href)).default;
const M = await createHalo({
  locateFile: (p) => path.join(engDir, p),
  print: () => {},
  printErr: (s) => console.error('ERR', s),
});

const layer = (kind = 0) => ({
  kind, dx: 0, dy: 0, k: 1, c: 0xffffff, c2: 0xffffff, sp: 0,
  font: -1, icons: -1, font2: -1, font3: -1, font4: -1, c3: 0xffffff,
  tap: -1, fx: 1, p: 0, hidden: false, p2: 0, p3: 0, t: '', u: '', i: '',
});

// 0 home, 1 left gallery, 2 right gallery — minimal layers (title+card so gallery rebuilds)
const screens = [
  { n: 'Home', l: [layer(0), layer(1)] },
  { n: 'GalL', l: [{ ...layer(10), t: 'Left' }, { ...layer(11), t: 'CardL', u: 'sub' }] },
  { n: 'GalR', l: [{ ...layer(10), t: 'Right' }, { ...layer(11), t: 'CardR', u: 'sub' }] },
];

const p = M.stringToNewUTF8(JSON.stringify(screens));
const n = M._studio_set(p);
M._free(p);
if (n < 3) throw new Error(`studio_set returned ${n}`);

if (typeof M._studio_mains !== 'function') throw new Error('no _studio_mains export');
M._studio_mains(-1, 1, 2); // up none, left=1, right=2
M._studio_side(0);
M._studio_pin(-1); // Try mode

const open = () => M._studio_open();
const frames = (ms = 800) => {
  const now = Date.now();
  for (let t = 0; t < ms; t += 32) M._web_frame(now + t, 2);
};

const cmd = (line) => {
  const q = M.stringToNewUTF8(line);
  M._web_command(q);
  M._free(q);
};

cmd('face');
frames(400);
let o = open();
if (o !== -1) throw new Error(`expected face (-1), got ${o}`);

cmd('swipe left');
frames(1200);
o = open();
console.log('after swipe left open=', o);
if (o !== 1) throw new Error(`swipe left expected gallery 1, got ${o}`);

cmd('face');
frames(1200);
o = open();
if (o !== -1) throw new Error(`back to face expected -1, got ${o}`);

cmd('swipe right');
frames(1200);
o = open();
console.log('after swipe right open=', o);
if (o !== 2) throw new Error(`swipe right expected gallery 2, got ${o}`);

console.log('TRY DUAL SMOKE OK');
