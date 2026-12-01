// Smoke + optional screenshots: home / gallery / shade / BT settings in Try (amoled206 WASM).
// Usage: node tools/bt_ui_try_smoke.mjs [--shots DIR]
import { pathToFileURL } from 'node:url';
import path from 'node:path';
import fs from 'node:fs';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(__dirname, '..');
const engDir = path.join(root, 'studio/web/build/amoled206');
const W = 410, H = 502;

const shotsIdx = process.argv.indexOf('--shots');
const shotsDir = shotsIdx >= 0 ? path.resolve(process.argv[shotsIdx + 1] || '') : null;

const createHalo = (await import(pathToFileURL(path.join(engDir, 'PopkaWatch.js')).href)).default;
const logs = [];
const M = await createHalo({
  locateFile: (p) => path.join(engDir, p),
  print: (s) => logs.push(String(s)),
  printErr: (s) => console.error('ERR', s),
});

const layer = (kind = 0, extra = {}) => ({
  kind, dx: 0, dy: 0, k: 1, c: 0xffffff, c2: 0xffffff, sp: 0,
  font: -1, icons: -1, font2: -1, font3: -1, font4: -1, c3: 0xffffff,
  tap: -1, fx: 1, p: 0, hidden: false, p2: 0, p3: 0, t: '', u: '', i: '',
  ...extra,
});

// kinds: date=0, clock=1, shade=42, title=10, card=11, scroll=13, arc=3, bluetooth=64
const screens = [
  { n: 'Home', l: [layer(0), layer(1), layer(42, { p2: 0 })] }, // shade look 0 = full
  {
    n: 'Gallery',
    l: [
      layer(10, { t: 'Gallery' }),
      layer(11, { t: 'Bluetooth', u: 'on, pair, media keys', i: String.fromCodePoint(0xF294), tap: 2 }),
      layer(13),
      layer(3),
    ],
  },
  { n: 'Bluetooth', l: [layer(64), layer(3)] },
];

const p = M.stringToNewUTF8(JSON.stringify(screens));
const n = M._studio_set(p);
M._free(p);
if (n < 3) throw new Error(`studio_set returned ${n}`);

M._studio_mains(-1, 1, -1); // left = gallery
M._studio_side(1); // single Left gallery (not dual)
M._studio_pin(-1);
M._studio_fn(0, 15, 24, 0, 0, 1, 1, 1, 0, 1);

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
const tap = (x, y, hold = 80) => {
  const t0 = Date.now();
  M._web_touch(1, x, y, t0);
  frames(hold);
  M._web_touch(0, x, y, t0 + hold);
  frames(400);
};

const crcTable = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c;
  }
  return t;
})();
const crc32 = (buf) => {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) c = crcTable[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
};
const u32 = (n) => {
  const b = Buffer.alloc(4);
  b.writeUInt32BE(n >>> 0, 0);
  return b;
};
const chunk = (type, data) => {
  const len = u32(data.length);
  const typeB = Buffer.from(type);
  const crc = u32(crc32(Buffer.concat([typeB, data])));
  return Buffer.concat([len, typeB, data, crc]);
};
const writePng = (file, rgba) => {
  const row = W * 4;
  const raw = Buffer.alloc((row + 1) * H);
  for (let y = 0; y < H; y++) {
    raw[y * (row + 1)] = 0;
    Buffer.from(rgba.buffer, rgba.byteOffset + y * row, row).copy(raw, y * (row + 1) + 1);
  }
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(W, 0);
  ihdr.writeUInt32BE(H, 4);
  ihdr[8] = 8; ihdr[9] = 6; // RGBA
  const png = Buffer.concat([
    Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]),
    chunk('IHDR', ihdr),
    chunk('IDAT', zlib.deflateSync(raw, { level: 9 })),
    chunk('IEND', Buffer.alloc(0)),
  ]);
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, png);
};
const shot = (name) => {
  if (!shotsDir) return;
  frames(100);
  const ptr = M._web_rgba();
  const rgba = M.HEAPU8.subarray(ptr, ptr + W * H * 4);
  const file = path.join(shotsDir, `${name}.png`);
  writePng(file, rgba);
  console.log('shot', file);
};

cmd('shade bt on');
cmd('face');
frames(500);
if (open() !== -1) throw new Error(`home expected -1, got ${open()}`);
shot('01-home');

cmd('swipe left');
frames(1400);
if (open() !== 1) throw new Error(`gallery expected 1, got ${open()}`);
shot('02-gallery');

M._studio_tap(1, 1); // gallery Bluetooth card
frames(1400);
if (open() !== 2) throw new Error(`BT settings via gallery expected 2, got ${open()}`);
shot('03-bt-settings');

cmd('face');
frames(1200);
cmd('shade open');
frames(1200);
if (open() !== -1) throw new Error(`shade on home expected open -1, got ${open()}`);
shot('04-shade');

// HALO_COMPACT full shade: BT tile at M=14,y=156,w≈186,h=58 → center ~107,185
tap(107, 185, 100);
frames(1400);
if (open() !== 2) throw new Error(`BT settings via shade expected 2, got ${open()}`);
shot('05-bt-from-shade');

console.log('TRY BT UI SMOKE OK');
if (shotsDir) {
  const py = path.join(root, '.venv', 'Scripts', 'python.exe');
  if (fs.existsSync(py)) {
    // no-op marker so callers know Pillow path exists for later tooling
    spawnSync(py, ['-c', 'print("shots ok")'], { stdio: 'inherit' });
  }
}
