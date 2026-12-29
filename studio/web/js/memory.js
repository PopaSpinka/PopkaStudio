// memory.js — the device memory window (list view): live SRAM/PSRAM/flash usage from the board (`meminfo` / `sys`)
// and the project's screens/modules with the flash size of the fonts and icons they use. Opened by the MEM button in
// the editor's right head (and in the start window's corner).
import { T } from './i18n.js';
import { state } from './state.js';

const $ = (id) => document.getElementById(id);
const X = '<svg viewBox="0 0 14 14" aria-hidden="true"><path d="M3 3l8 8M11 3l-8 8"/></svg>';
const el = (tag, cls, text) => Object.assign(document.createElement(tag), { className: cls, ...(text !== undefined && { textContent: text }) });
let open = null;

function kb(v) {
  const n = Number(v) || 0;
  if (n >= 1024 * 1024) return (n / (1024 * 1024)).toFixed(2) + ' MB';
  if (n >= 1024) return (n / 1024).toFixed(1) + ' MB';
  return Math.round(n) + ' KB';
}
function bytes(v) {
  const n = Number(v) || 0;
  if (n >= 1024 * 1024) return (n / 1024 / 1024).toFixed(2) + ' MB';
  if (n >= 1024) return (n / 1024).toFixed(0) + ' KB';
  return n + ' B';
}

export function initMemory() {
  for (const id of ['mem-btn', 'start-mem']) {
    const b = $(id);
    if (b) b.addEventListener('click', (e) => { e.stopPropagation(); openMemory(); });
  }
}

export function openMemory() {
  if (open) return open;
  const ov = el('div', 'mem-ov');
  ov.innerHTML = `<section class="mem-win" role="dialog" aria-label="Device memory" tabindex="-1">
      <button class="upd-x mem-x" aria-label="Close">${X}</button>
      <div class="mem-head"><div><b>Device memory</b><span>Live SRAM, PSRAM and flash usage from the board, and what the project's screens use.</span></div>
        <button type="button" class="ghost small mem-refresh">Refresh</button></div>
      <div class="mem-body"></div>
      <div class="mem-note"></div>
    </section>`;
  document.body.append(ov);
  requestAnimationFrame(() => ov.classList.add('on'));
  const q = (s) => ov.querySelector(s);
  q('.mem-head b').textContent = T('Device memory');
  q('.mem-head span').textContent = T('Live SRAM, PSRAM and flash usage from the board, and what the project\'s screens use.');
  q('.mem-refresh').textContent = T('Refresh');
  q('.mem-x').setAttribute('aria-label', T('Close'));
  q('.mem-win').setAttribute('aria-label', T('Device memory'));

  const close = () => {
    document.removeEventListener('keydown', keys, true);
    ov.classList.remove('on');
    setTimeout(() => ov.remove(), 200);
    open = null;
  };
  const keys = (e) => {
    if (e.key === 'Escape') e.stopPropagation(), e.preventDefault(), close();
    if (ov.contains(e.target)) e.stopPropagation();
  };
  document.addEventListener('keydown', keys, true);
  ov.addEventListener('pointerdown', (e) => { if (e.target === ov) close(); });
  q('.mem-x').onclick = close;

  const note = (text) => { q('.mem-note').textContent = text || ''; };
  const bar = (fraction, cls = '') => {
    const wrap = el('div', 'mem-bar ' + cls);
    const fill = el('i', '');
    fill.style.width = Math.max(0, Math.min(100, fraction * 100)).toFixed(1) + '%';
    wrap.append(fill);
    return wrap;
  };
  const row = (label, value, fraction, cls = '') => {
    const r = el('div', 'mem-row');
    r.append(el('span', 'mem-row-l', label), el('span', 'mem-row-v', value), bar(fraction || 0, cls));
    return r;
  };
  const card = (title, main, sub, fraction, cls) => {
    const c = el('div', 'mem-card ' + cls);
    c.append(el('div', 'mem-card-h', title), el('div', 'mem-card-v', main));
    if (fraction !== null) c.append(bar(fraction, cls));
    if (sub) c.append(el('div', 'mem-card-sub', sub));
    return c;
  };

  const render = (d) => {
    const body = q('.mem-body');
    body.replaceChildren();
    const dev = d.device || {};
    const mi = dev.meminfo || {};
    const sy = dev.sys || {};
    const internal = mi.internal || {};
    const psram = mi.psram || {};
    const flash = mi.flash || {};
    const agent = mi.agent || {};
    if (d.device_error) {
      body.append(el('div', 'mem-warn', T('Board memory is not available: {0}', T(d.device_error))));
    }
    // --- summary cards ---
    const cards = el('div', 'mem-cards');
    if (internal.total_kb) {
      const used = internal.total_kb - internal.free_kb;
      cards.append(card(T('SRAM heap'), `${used} / ${internal.total_kb} KB`,
        T('free {0} KB · largest block {1} KB · lowest {2} KB · DMA free {3} KB', internal.free_kb, internal.largest_kb,
          internal.lowest_kb, internal.dma_free_kb), used / internal.total_kb, 'sram'));
    }
    if (psram.total_kb) {
      const used = psram.total_kb - psram.free_kb;
      cards.append(card('PSRAM', `${used} / ${psram.total_kb} KB`,
        T('free {0} KB · largest block {1} KB', psram.free_kb, psram.largest_kb), used / psram.total_kb, 'psram'));
    }
    if (d.flash_total_bytes) {
      const appPart = flash.app_part_bytes || 0;
      const dataPart = flash.data_bytes || 0;
      const used = d.app_bin_bytes + d.music_bin_bytes + (agent.store_data_bytes || 0);
      const mb = Math.round(d.flash_total_bytes / (1024 * 1024));
      cards.append(card(T('Flash {0} MB', mb), bytes(used) + ' ' + T('used'),
        T('app partition {0} · data {1} · NVS {2}', bytes(appPart), bytes(dataPart), bytes(flash.nvs_bytes || 0)),
        used / d.flash_total_bytes, 'flash'));
    }
    body.append(cards);

    // --- what takes PSRAM ---
    if (psram.total_kb) {
      const usedBytes = (psram.total_kb - psram.free_kb) * 1024;
      const voiceBuf = (agent.ring_bytes || 0) + (agent.spk_bytes || 0) + (agent.msg_bytes || 0) + (agent.esc_bytes || 0); // (allocated on the first question)
      const snapBuf = flash.store_bytes ? (flash.store_bytes || 0) + 4096 : 0; // the assistant's snapshot + base64 buffers (boards with it)
      const agentBuf = voiceBuf + snapBuf;
      const storeData = agent.store_data_bytes || 0;
      const other = Math.max(0, usedBytes - agentBuf - storeData);
      const sec = el('div', 'mem-sec');
      sec.append(el('div', 'mem-sec-h', 'PSRAM — ' + T('what takes it')));
      const max = Math.max(usedBytes, 1);
      if (voiceBuf) sec.append(row(T('AI assistant: microphone & voice buffers'), bytes(voiceBuf), voiceBuf / max, 'psram'));
      if (snapBuf) sec.append(row(T('AI assistant: snapshot & protocol buffers'), bytes(snapBuf), snapBuf / max, 'psram'));
      if (storeData) sec.append(row(T('AI assistant: sessions and memory'), bytes(storeData), storeData / max, 'psram'));
      sec.append(row(T('Other: screen buffers, audio, project'), bytes(other), other / max, 'psram'));
      sec.append(row(T('Free'), bytes(psram.free_kb * 1024), psram.free_kb * 1024 / (psram.total_kb * 1024), 'free'));
      body.append(sec);
    }

    // --- flash breakdown ---
    {
      const sec = el('div', 'mem-sec');
      sec.append(el('div', 'mem-sec-h', 'Flash — ' + T('what takes it')));
      const total = d.flash_total_bytes || (16 * 1024 * 1024);
      const items = [ // counted: a piece of flash of its own; the fonts and icons are already inside the app image
        [T('Firmware (app image)'), d.app_bin_bytes, 'flash', true],
        [T('Project fonts and icons in firmware'), d.assets_total, 'flash', false],
        [T('Music in ffat'), d.music_bin_bytes, 'flash', true],
      ];
      if (agent.store_data_bytes) items.push([T('AI sessions and memory'), agent.store_data_bytes, 'flash', true]);
      if (flash.nvs_bytes) items.push(['NVS', flash.nvs_bytes, 'flash', true]);
      let sum = 0;
      for (const [label, n, cls, counted] of items) {
        if (counted) sum += n || 0;
        sec.append(row(label, bytes(n), (n || 0) / total, cls));
      }
      sec.append(row(T('Free'), bytes(Math.max(0, total - sum)), Math.max(0, total - sum) / total, 'free'));
      body.append(sec);
    }

    // --- SRAM detail: tasks ---
    if (sy.tasks && sy.tasks.length) {
      const sec = el('div', 'mem-sec');
      sec.append(el('div', 'mem-sec-h', 'SRAM — ' + T('tasks (free stack)')));
      for (const t of sy.tasks.filter((x) => !x.name.startsWith('IDLE')).slice(0, 10)) {
        const r = el('div', 'mem-task');
        r.append(el('span', 'mem-task-n', t.name), el('span', 'mem-task-v', `${t.stack_free} B` + (t.cpu ? ` · ${t.cpu}%` : '')));
        sec.append(r);
      }
      if (sy.display) sec.append(el('div', 'mem-sys', 'display: ' + sy.display));
      body.append(sec);
    }

    // --- project screens ---
    const screens = d.screens || [];
    if (screens.length) {
      const sec = el('div', 'mem-sec');
      sec.append(el('div', 'mem-sec-h', T('Project screens and modules — fonts & icons in flash')));
      if (!d.build_fresh) sec.append(el('div', 'mem-sys', T('The build is older than the project — press Load to refresh these numbers.')));
      const max = Math.max(...screens.map((s) => s.bytes || 0), 1);
      const table = el('ul', 'mem-screens');
      for (const s of screens) {
        const li = el('li', 'mem-screen');
        const top = el('div', 'mem-screen-top');
        top.append(el('b', '', s.name || '—'), el('span', 'mem-screen-meta', T('{0} layers', s.layers)),
          el('span', 'mem-screen-v', bytes(s.bytes)));
        li.append(top);
        li.append(bar((s.bytes || 0) / max, 'screen'));
        if (s.assets && s.assets.length && s.bytes > 0) {
          li.append(el('div', 'mem-screen-a', s.assets.slice(0, 4).map((a) => `${a.name} ${bytes(a.bytes)}`).join(' · ') +
            (s.assets.length > 4 ? ' …' : '')));
        }
        table.append(li);
      }
      sec.append(table);
      body.append(sec);
    }
    body.append(el('div', 'mem-foot-info', T('Fonts and icons of shared layers are counted in each screen that uses them. Assets in the firmware total: {0}.', bytes(d.assets_total || 0))));
  };

  const load = async () => {
    note(T('Reading memory…'));
    try {
      const port = (($('board-port') && $('board-port').value) || '').replace(/^wifi:.*$/, '');
      const qs = new URLSearchParams({ p: state.pid || '1' });
      if (port) qs.set('port', port);
      const r = await fetch('/api/memory?' + qs);
      const j = await r.json();
      render(j);
      note(T('Updated {0}', new Date().toLocaleTimeString()));
    } catch (e) {
      note(T('PopkaStudio is not running'));
    }
  };
  q('.mem-refresh').onclick = load;
  load();
  open = { ov };
  q('.mem-win').focus();
  return open;
}
