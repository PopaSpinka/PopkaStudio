// memory.js — the Memory window (zimixin's idea and first version, PR #36): how full the board on USB is — the program and
// the room for it, the chip's own memory, the PSRAM; its tasks folded under them. From the board's menu (board.js: Memory);
// asked at every opening and by ↻, never by itself (a port opened again and again can hang the chip): studio.py
// /api/memory, the board's command sys — the board goes on as it was.
import { T, RU } from './i18n.js';

const X = '<svg viewBox="0 0 14 14" aria-hidden="true"><path d="M3 3l8 8M11 3l-8 8"/></svg>';
const AGAIN = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M13 8a5 5 0 1 1-1.6-3.7"/><path d="M13 2.5v3h-3"/></svg>';
const MB = 1048576, TIGHT = 0.95;  // (nearly full: the bar is amber)
const LOW = 300;  // (a stack with less than this left: docs/instruments.md, sys)

const num = (n, digits = 0) => n.toLocaleString(RU ? 'ru' : 'en', { minimumFractionDigits: digits, maximumFractionDigits: digits });
const size = ({ used, of, free }) => (!of ? T`${num(free / 1024)} KB free` : of < MB ? T`${num(used / 1024)} of ${num(of / 1024)} KB`
  : T`${num(used / MB, 2)} of ${num(of / MB, 2)} MB`);
const el = (tag, cls, text = '') => Object.assign(document.createElement(tag), { className: cls, textContent: text });

export function openMemory(port) {
  const ov = el('div', 'upd-ov');
  ov.innerHTML = `<section class="upd-win small mem-win" role="dialog" aria-label="Memory" tabindex="-1">
      <button class="icon-btn mem-again" title="Refresh" aria-label="Refresh">${AGAIN}</button>
      <button class="upd-x" aria-label="Close">${X}</button>
      <div class="upd-h"><b>Memory</b></div>
      <p class="mem-note" hidden></p>
      <div class="mem-rows"></div>
      <details class="mem-tasks" hidden><summary>Tasks</summary><div translate="no"></div></details>
    </section>`;
  const q = (s) => ov.querySelector(s), again = q('.mem-again'), note = q('.mem-note'), tasks = q('.mem-tasks');
  const rows = Object.fromEntries([['program', 'Program'], ['ram', 'Internal memory'], ['psram', 'PSRAM']].map(([key, name]) => {
    const r = el('div', 'mem-row');
    r.append(el('span', '', name), el('b', '', '…'), el('i', ''));
    q('.mem-rows').append(r);
    return [key, r];
  }));

  const show = (j) => {
    for (const [key, r] of Object.entries(rows)) {
      const m = j[key], full = m?.of ? m.used / m.of : 0;
      r.hidden = key === 'psram' && !m;  // (a board without it)
      r.classList.toggle('tight', full > TIGHT);
      r.style.setProperty('--full', `${full * 100}%`);
      r.lastChild.hidden = !m?.of;
      r.children[1].textContent = m ? size(m) : T('shown after a Load');  // (a firmware that doesn't say it yet)
    }
    tasks.hidden = !j.tasks.length;
    tasks.lastChild.replaceChildren(el('span', ''), el('span', '', T('Stack left')), el('span', '', T('CPU')),
      ...j.tasks.sort((a, b) => a.stack - b.stack).flatMap((t) => [el('span', '', t.name), el('span', t.stack < LOW ? 'low' : '', T`${num(t.stack)} B`),
        el('span', '', `${num(t.cpu, 1)} %`)]));
  };
  const ask = async () => {
    again.disabled = true;
    again.classList.add('spin');
    let j = { error: 'PopkaStudio is not running' };
    try {
      j = await (await fetch('/api/memory', { method: 'POST', body: JSON.stringify({ port }) })).json();
    } catch (e) { /* studio.py is gone */ }
    again.disabled = false;
    again.classList.remove('spin');
    note.hidden = !j.error;
    note.textContent = j.error || '';
    q('.mem-rows').hidden = !!j.error;
    if (j.error) tasks.hidden = true;
    else show(j);
  };
  const close = () => {
    document.removeEventListener('keydown', keys, true);
    ov.classList.remove('on');
    setTimeout(() => ov.remove(), 200);
  };
  const keys = (e) => {
    if (e.key === 'Escape') e.stopPropagation(), e.preventDefault(), close();
    if (ov.contains(e.target)) e.stopPropagation();  // (the editor's own keys wait)
  };
  document.addEventListener('keydown', keys, true);
  ov.addEventListener('pointerdown', (e) => { if (e.target === ov) close(); });
  q('.upd-x').onclick = close;
  again.onclick = ask;
  document.body.append(ov);
  requestAnimationFrame(() => ov.classList.add('on'));
  q('.mem-win').focus({ preventScroll: true });
  ask();
}
