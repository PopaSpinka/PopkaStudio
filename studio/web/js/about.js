// about.js — the About window (variant 4 of web/mockups/about2.html, 6 Nov 2026): the heart at the top right, left of
// the board. No × and no Close: Esc or a click beside the window closes it. Tabs About · Credits (the track of the
// start window slides). About: a small watch with the name, who made PopkaStudio and with whom, the links, the version's
// row — the update's state (update.js) with its button: Check / What's new / Try again, a bar while an update runs —
// the contact, and support in two cards (variant 2 of web/mockups/support.html, 23 Nov 2026): subscribe on YouTube
// (?sub_confirmation=1 — YouTube asks "Subscribe?" at once) and "Runs on tokens" — Chip in opens a menu of GitHub
// Sponsors, Buy Me a Coffee and Boosty. A newer version out: the heart opens "What's new" instead (About is a link there).
// "Back to 3.10" in the version's row (20 Dec 2026): the version the last update replaced, asked once more in the same
// row; a tick — the projects as they were then too (studio.py back_job).
import { updatesPending, openUpdates, updateInfo, checkNow, onUpdates, restartStudio } from './update.js';
import { T } from './i18n.js';

const $ = (id) => document.getElementById(id);
const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
let openIt = () => {};
export const openAbout = () => openIt();

export function initAbout() {
  const box = $('about'), win = $('about-win'), st = $('about-st'), act = $('about-act'), back = $('about-back');
  const shown = () => box.classList.contains('on');
  let version = '', phase = '', run = null, timer = 0;  // (phase: '' — as updateInfo says; 'checking', 'error', 'back' — asked)

  // the version's row: what update.js knows (checked: up to date / newer out), or what goes on now
  const row = () => {
    const i = updateInfo(), v = esc(i?.version || version), old = i?.back;
    let cls = '', html = `<b>${v}</b>`, btn = 'Check', blue = false, second = old ? T`Back to ${old.v}` : '';
    if (run?.state === 'running') {
      cls = 'run', html = `<span class="ab-bar"><i style="width:${run.pct}%"></i></span><span class="dim">${run.back ? T`Going back ${run.pct}%` : T`Updating ${run.pct}%`}</span>`, btn = second = '';
    } else if (run?.back && ['done', 'restarting', 'error'].includes(run.state)) {
      cls = run.state === 'error' ? 'error' : 'ok', second = '', blue = true;
      html = run.state === 'error' ? `<i class="ab-dot"></i>${esc(T(run.error))}` : `<i class="ab-dot"></i><b>${esc(run.to || '')}</b><span class="dim">${esc(T(run.note || ''))}</span>`;
      btn = run.state === 'done' ? 'Restart' : '';
    } else if (phase === 'back' && old) {
      html = `<b>${T`Back to ${old.v}?`}</b>${old.projects ? `<label class="ab-tick"><input type="checkbox"><span>${T('Projects as they were then, too ({0})', old.projects)}</span></label>` : ''}`;
      btn = 'Go back', second = 'Cancel', blue = true;
    } else if (phase === 'checking') {
      html = `<i class="ab-spin"></i><b>${v}</b><span class="dim">· Checking…</span>`, btn = '';
    } else if (i?.newer?.length) {
      cls = 'new', html = `<i class="ab-dot"></i><b>${T`${esc(i.newer[0].v)} is out`}</b><span class="dim">${T`· you have ${v}`}</span>`;
      btn = run?.state === 'done' ? 'Restart' : "What's new", blue = true;
    } else if (phase === 'error') {
      cls = 'error', html = `<i class="ab-dot"></i>Can't reach GitHub`, btn = 'Try again';
    } else if (i?.latest) {
      cls = 'ok', html = `<i class="ab-dot"></i><b>${v}</b><span class="dim">· Up to date</span>`;
    }
    st.className = 'ab-st ' + cls, st.innerHTML = html;
    act.hidden = !btn, act.textContent = btn, act.classList.toggle('blue', blue);
    back.hidden = !second, back.textContent = second;
  };
  const follow = async () => {  // (an update going on: its percent here while About is open)
    clearTimeout(timer);
    try { run = await (await fetch('/api/update?status=1')).json(); } catch (e) { run = null; }
    row();
    if (shown() && run?.state === 'running') timer = setTimeout(follow, 500);
  };
  back.addEventListener('click', () => { phase = phase === 'back' ? '' : 'back', row(); });
  const goBack = async () => {
    const projects = !!st.querySelector('input')?.checked;
    phase = '', run = { back: true, state: 'running', pct: 0 }, row();
    const r = await fetch('/api/update', { method: 'POST', body: JSON.stringify({ back: true, projects }) }).catch(() => null);
    const j = r ? await r.json().catch(() => ({})) : { error: 'PopkaStudio is not running' };
    if (r?.ok) return follow();
    run = { back: true, state: 'error', error: j.error === 'Busy' ? 'A Load is running: try again when it ends' : j.error || 'It stopped' }, row();
  };
  act.addEventListener('click', async () => {
    if (phase === 'back') return goBack();
    if (run?.back && run.state === 'done') return restartStudio(run.to, (s) => { run = { ...run, ...s }, row(); });
    if (updateInfo()?.newer?.length) return close(), openUpdates();  // (What's new / Restart: that window does it)
    phase = 'checking', row();
    try {
      const i = await checkNow();
      phase = '';
      if (i.error) phase = 'error';
    } catch (e) { phase = 'error'; }
    row();
  });
  onUpdates(row);

  const tab = (n) => {
    win.dataset.step = String(n);
    $('about-tab1').classList.toggle('on', n === 1), $('about-tab2').classList.toggle('on', n === 2);
  };
  const open = () => {
    win.classList.add('instant'), tab(1);
    requestAnimationFrame(() => win.classList.remove('instant'));
    box.classList.add('on'), box.setAttribute('aria-hidden', 'false');
    phase = phase === 'checking' ? phase : '', run = run?.state === 'running' ? run : null, row(), follow();
    win.focus({ preventScroll: true });
  };
  // Chip in: the menu of the three services over the gold card; a click anywhere else, a pick or Esc closes it
  const chip = $('about-chip'), menu = $('about-menu');
  const pop = (on) => { menu.hidden = !on, chip.setAttribute('aria-expanded', String(on)); };
  const close = () => { clearTimeout(timer), pop(false), box.classList.remove('on'), box.setAttribute('aria-hidden', 'true'); };
  openIt = open;
  win.tabIndex = -1;
  $('about-btn').addEventListener('click', () => (updatesPending() ? openUpdates() : open()));
  $('about-tab1').addEventListener('click', () => tab(1));
  $('about-tab2').addEventListener('click', () => tab(2));
  chip.addEventListener('click', () => pop(menu.hidden));
  menu.addEventListener('click', (e) => { if (e.target.closest('a')) pop(false); });
  box.addEventListener('pointerdown', (e) => {
    if (e.target === box) close();  // (a click beside the window)
    else if (!menu.hidden && !e.target.closest('.ab-chip-w')) pop(false);
  });
  addEventListener('keydown', (e) => {
    if (e.key === 'Escape' && shown()) e.stopPropagation(), (menu.hidden ? close() : pop(false));
  }, true);
  fetch('/api/about').then((r) => r.json()).then((a) => { version = a.version, $('about-ver').textContent = 'v' + a.version, row(); }).catch(() => {});
  buildTag();
}

// The corner (bottom right): the version and the commit studio.py runs; "restart" when the repository moved on since
// it started (its code is older: close and open the app). Checked again when the window comes back to the front
function buildTag() {
  const tag = $('build-tag');
  const look = () => fetch('/api/about', { cache: 'no-store' }).then((r) => r.json()).then((a) => {
    const old = a.build && a.head && a.build !== a.head;
    tag.textContent = 'v' + a.version + (a.build ? ' · ' + a.build : '') + (old ? ' · ' + T('restart') : '');
    tag.classList.toggle('old', !!old);
    tag.title = old ? T`The studio runs ${a.build}, the folder has ${a.head}: close and open the app` : '';
  }).catch(() => {});
  look();
  addEventListener('focus', look);
  document.addEventListener('visibilitychange', () => { if (!document.hidden) look(); });
}
