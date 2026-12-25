// start.js — the start window, over the editor (blurred behind it), in two steps that slide: 1 the boards and their
// projects in one window (since 17 Nov 2026, variant I of web/mockups/boards.html) — every board in a column on the left
// (its picture, name, screen and how many projects; a board not ready yet is shown as Soon), on the right the picked
// one: its picture, what it is and what it has (its passport's "about" and "has"), and its projects — a new one, or one
// of them to open, rename or delete; under them Development (since 20 Dec 2026): whole screens, each a firmware of its
// own (development/; whole.js — its page), and ready projects; 2 a new one's name. It shows when the page starts; again
// from the top left
// (PopkaStudio or the project's name), at the open project's board. A project's circle is its watch face: the picture
// the page makes a while after each save (thumbSoon), kept next to the project by studio.py.
import { state, on, openProject, closeProject, change, projectName, home, screens, newLayer, FACE_SCREEN, saveAndRemember } from './state.js';
import { BOARD, WAY, TW, TH, cornerCss } from './screen.js';
import { engines } from './engine.js';
import { preview } from './previews.js';
import { justUpdated } from './update.js';
import { onOpenScreen, pieceOf, pieces, pieceName, bigPieces, loadPieces, onPieces, tellPieces, newScreen, renamePiece, deletePiece } from './pieces.js';
import { openWhole, closeWhole, wholeOpen, initWhole } from './whole.js';
import { T, RU, ago, wayName } from './i18n.js';

const $ = (id) => document.getElementById(id);
let boards = [], projects = [], board = null, way = null, kind = null, opened = false, onOpen = null, ready = null;
let yt = [], tab = 'boards', ytBoard = null;  // the ready projects (studio/youtube), the tab shown, the YouTube tab's board (null — all)

const ICON = {
  check: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="m5 12.5 4.5 4.5L19 7.5"/></svg>',
  plus: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 5v14M5 12h14"/></svg>',
  trash: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 7h14M10 7V5h4v2M7 7l1 12h8l1-12"/></svg>',
  pen: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 19h3.5L18.5 9 15 5.5 5 15.5zM13 7.5 16.5 11"/></svg>',
};
const make = (tag, cls, text) => Object.assign(document.createElement(tag), { className: cls, ...(text !== undefined && { textContent: text }) });

// The board's picture: its photo; without one, drawn — black glass round its screen and a face on it (art: a picture
// the board's code drew — since 11 Nov 2026 the user's own: the round one — Project 1's face, the rectangular one — test's home);
// a round one without art — a metal ring with its two buttons (PWR above the middle, BOOT below) round the screen, and
// on the screen HaloWatch's face drawn by the board's own code (previews.js); one not ready — a screen
function picture(b, cls = '') {
  if (b.photo) return Object.assign(new Image(), { src: b.photo, alt: '', className: 'bphoto ' + cls, draggable: false });
  if (b.drawn === 'rect') {  // a rectangular board: drawn, black glass round its screen
    const el = document.createElement('div');
    el.className = 'rectboard ' + cls;
    const img = el.appendChild(Object.assign(new Image(), { src: b.art, alt: '', draggable: false }));
    const [w, h] = b.art_size || [b.w, b.h];  // (the glass round the screen: 1/16 of its width, 0.14 of its height)
    el.style.aspectRatio = `${w * 1.0625} / ${h * 1.14}`;
    if (b.corner) {  // a round-cornered screen (the 2.06): cut as its glass, the glass round it with corners about the same middles
      // (by the shorter side: a picture may lie the other way than the passport's w × h — the C6's is wide)
      const r = b.corner * Math.min(w, h) / Math.min(b.w, b.h), gw = w * 1.0625, gh = h * 1.14;
      img.style.borderRadius = cornerCss(w, h, r);
      el.style.borderRadius = `${+((r + (gw - w) / 2) / gw * 100).toFixed(2)}% / ${+((r + (gh - h) / 2) / gh * 100).toFixed(2)}%`;
    }
    return el;
  }
  if (b.drawn === 'round' && b.art) {  // the round board, drawn as the rectangular one: black glass round its round screen
    const el = document.createElement('div');
    el.className = 'roundboard ' + cls;
    el.append(Object.assign(new Image(), { src: b.art, alt: '', draggable: false }));
    return el;
  }
  if (b.drawn !== 'round') {  // a screen and nothing round it, in its own proportions
    const el = Object.assign(document.createElement('div'), { className: 'drawn ' + cls });
    if (b.w && b.h) el.style.aspectRatio = `${b.w} / ${b.h}`, el.classList.toggle('tall', b.h > b.w);
    return el;
  }
  const el = document.createElement('div');
  el.className = 'rboard ' + cls;
  el.innerHTML = '<i class="rb-btn pwr"></i><i class="rb-btn boot"></i><span class="rb-scr"></span>';
  preview('board:face', () => {
    const s = { id: 'pv', layers: [] };
    for (const kind of FACE_SCREEN) s.layers.push(newLayer(kind, null, s));
    return s.layers;
  }, true, 320).then((url) => {
    if (url) el.querySelector('.rb-scr').append(Object.assign(new Image(), { src: url, alt: '', draggable: false }));
  });
  return el;
}

const thumbUrl = (p) => `/api/thumb?p=${p.id}&v=${p.thumb}`;
// The picked board's projects of one kind: plain ones (null) or PopkaWatch ones ('popkawatch': the 2.06 worn as a watch)
// (a copy from the YouTube tab — not here: it opens from its card there, the Boards tab is the working projects; neither
// is one that stands in Development)
const mine = (k = null) => projects.filter((p) => p.board === board && (p.kind || null) === k && !p.yt && !made().some((q) => q.of === p.id));
// … and what is made for it beside them: whole screens, ready projects (of — the project itself: PopkaMaps, its author's)
const made = () => bigPieces(board).filter((p) => !p.of || projects.some((q) => q.id === p.of));
const current = () => boards.find((b) => b.id === board);

function names(b) {
  const t = document.createElement('span');
  t.className = 'names';
  t.innerHTML = '<span class="maker"></span><span class="bname"></span><span class="spec"></span>';
  t.children[0].textContent = (b.maker || '').toUpperCase();
  t.children[1].textContent = b.title || b.name;
  t.children[2].textContent = b.spec || b.screen || '';
  if (b.community?.by) {  // a board someone else added (its passport's "community"): they tested it on the real board, not PopaSpinka
    const by = Object.assign(document.createElement('span'), { className: 'by', textContent: T`Community · by ${b.community.by}` });
    t.append(by);
  }
  return t;
}

// ---------- The YouTube tab: PopaSpinka's ready projects from the videos (studio.py: /api/youtube) ----------
// The tabs show only when there is something ready. On the left — which board (All, then each board that has one), on
// the right a card a project: the video's cover (its own picture, or drawn — the name and the project's watch face in
// its glass), the play mark with the video's length (a link to the video), the name, the date, the board. A click
// makes the user's own copy (or finds the one made before) and opens it as any project.
function setTab(t) {
  tab = t === 'yt' && yt.length ? 'yt' : 'boards';
  $('start-win').dataset.tab = tab;
  for (const b of $('start-tabs').children) b.classList.toggle('on', b.dataset.tab === tab), b.setAttribute('aria-selected', String(b.dataset.tab === tab));
  ytMenu(false), ytPage(null);
}

// The coin's menu (About's three services): on the cards' head (yt-chip) or on a project's page (ytp-chip)
const MENUS = [['yt-chip', 'yt-menu'], ['ytp-chip', 'ytp-menu']];
const ytMenu = (on, chip = null) => {
  for (const [c, m] of MENUS) $(m).hidden = !(on && c === chip), $(c).setAttribute('aria-expanded', String(on && c === chip));
};
const ytMenuOpen = () => MENUS.some(([, m]) => !$(m).hidden);

function ytDate(iso) {
  const d = new Date(iso + 'T12:00');
  if (!iso || isNaN(d)) return '';
  return d.toLocaleDateString(RU ? 'ru-RU' : 'en-GB', { day: 'numeric', month: 'short', ...(d.getFullYear() !== new Date().getFullYear() && { year: 'numeric' }) });
}

// One project built for several boards (info.json "group", 18 Dec 2026 — the user: "one card; inside it, the choice of
// the boards it is for"): its builds in the boards' order
const ytKin = (p) => (p.group ? yt.filter((q) => q.group === p.group) : [p])
  .sort((x, y) => boards.findIndex((b) => b.id === x.board) - boards.findIndex((b) => b.id === y.board));

function ytCard(p, kin = [p]) {
  const b = boards.find((x) => x.id === p.board), o = b.orientations?.[p.orientation], w = o?.w || b.w, h = o?.h || b.h;
  const el = make('div', 'yt-card');
  el.tabIndex = 0;
  const cover = make('span', 'yt-cover');
  if (/^#[0-9a-f]{6}$/i.test(p.color)) cover.style.setProperty('--c', p.color);
  if (p.cover) cover.append(Object.assign(new Image(), { className: 'whole', alt: '', draggable: false, src: `/api/youtube/pic?p=${p.id}&f=cover&v=${p.cover}` }));
  else {
    const name = make('b', '', p.title), long = Math.max(...p.title.split(/\s+/).map((w) => w.length));
    if (long > 6) name.style.fontSize = `${(8.8 * 6.6 / long).toFixed(2)}cqw`;  // (a long word stays whole, smaller)
    cover.append(name);
    if (p.screen) {  // its watch face in its glass: 68 % of the cover's height, no wider than 38 % of it
      const scr = make('span', 'yt-scr');
      scr.style.height = `${Math.min(68, 38 * (16 / 9) * h / w).toFixed(1)}%`;
      scr.style.aspectRatio = `${w} / ${h}`;
      scr.style.borderRadius = b.shape === 'round' ? '50%' : b.corner ? cornerCss(w, h, b.corner) : '5%';
      scr.append(Object.assign(new Image(), { alt: '', draggable: false, src: `/api/youtube/pic?p=${p.id}&f=screen&v=${p.screen}` }));
      cover.append(scr);
    }
  }
  if (p.video) {
    const play = Object.assign(make('a', 'yt-play'), { href: /^https?:/.test(p.video) ? p.video : `https://youtu.be/${encodeURIComponent(p.video)}`,
      target: '_blank', rel: 'noopener', title: 'Watch the video' });
    play.append(make('i', 'yt-mark'), p.length);
    play.onclick = (e) => e.stopPropagation();
    cover.append(play);
  }
  if (p.demo) cover.append(make('span', 'yt-demo', 'DEMO'));
  const t = make('div', 't');
  t.append(make('b', '', p.title), make('span', '', ytDate(p.date)));
  const of = (q) => boards.find((x) => x.id === q.board);
  el.append(cover, t, make('div', 's', kin.length > 1 ? kin.map((q) => of(q).short || of(q).name).join(' · ') : b.title || b.name));
  if (p.tagline) el.title = p.tagline;
  el.onclick = () => ytPage(p);
  el.onkeydown = (e) => { if (e.key === 'Enter' && e.target === el) ytPage(p); };
  return el;
}

// A project's page (web/mockups/yt-project2.html, variant 5): its name, the steps to make one's own — buy the board
// (the shop's link with a fair note), print the case (its 3D models; no link yet — "soon"), load it (Open project: the
// user's own copy, ytUse), the iPhone app — and its watch face with what is inside. null — back to the cards.
const SVG = {
  out: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M14 5h5v5M19 5l-8 8M17 14v5H5V7h5"/></svg>',
  load: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v11M7 10l5 5 5-5M5 20h14"/></svg>',
  leaf: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 19c0-8 5-14 15-14 0 10-6 15-14 15"/><path d="M5 19 13 11"/></svg>',
  apple: '<svg class="f" viewBox="0 0 16 16" aria-hidden="true"><path d="M11.2 8.5c0-1.6 1.3-2.4 1.4-2.4-.8-1.1-2-1.3-2.4-1.3-1-.1-2 .6-2.5.6s-1.3-.6-2.2-.6C4.4 4.8 3.3 5.5 2.7 6.6c-1.2 2.1-.3 5.2.9 6.9.6.8 1.2 1.7 2.1 1.7.8 0 1.2-.5 2.2-.5s1.3.5 2.2.5c.9 0 1.5-.8 2-1.7.6-.9.9-1.8.9-1.9 0 0-1.8-.7-1.8-3.1zM9.6 3.6c.5-.6.8-1.4.7-2.2-.7 0-1.5.5-2 1.1-.4.5-.8 1.3-.7 2.1.8.1 1.5-.4 2-1z"/></svg>',
};
// (its own page since 3.12; the studios before it open the README's "The iPhone app" — that heading stays there)
const IPHONE_APP = `https://github.com/PopaSpinka/PopkaStudio/blob/main/docs/iphone-app${RU ? '.ru' : ''}.md`;
const SUBSCRIBE = 'https://www.youtube.com/@PopaSpinka?sub_confirmation=1';

function ytLink(text, url, cls = '') {
  const a = Object.assign(make('a', 'ytp-btn' + cls), { href: url, target: '_blank', rel: 'noopener' });
  a.innerHTML = text;
  return a;
}

function ytPage(p) {
  ytMenu(false);
  $('yt-page').hidden = !p;
  if (!p) return;
  const b = boards.find((x) => x.id === p.board), o = b.orientations?.[p.orientation], w = o?.w || b.w, h = o?.h || b.h;
  $('ytp-title').textContent = p.title;
  $('ytp-tag').textContent = p.tagline;
  const kin = ytKin(p);  // (built for several boards: which one — each has its own shop link and its own project)
  $('ytp-boards').hidden = kin.length < 2;
  $('ytp-boards').replaceChildren(...(kin.length < 2 ? [] : kin.map((q) => {
    const kb = boards.find((x) => x.id === q.board), el = make('button', q === p ? 'on' : '', kb.short || kb.name);
    el.setAttribute('role', 'radio'), el.setAttribute('aria-checked', String(q === p));
    el.onclick = () => ytPage(q);
    return el;
  })));
  const v = $('ytp-video');
  v.hidden = !p.video;
  if (p.video) v.href = /^https?:/.test(p.video) ? p.video : `https://youtu.be/${encodeURIComponent(p.video)}`;
  const steps = [];
  const step = (title, sub, acts, go = false, fair = false) => {
    const li = make('li', go ? 'go' : ''), txt = make('div'), act = make('div', 'ytp-acts');
    txt.append(make('b', '', title), make('div', 's', sub));
    if (fair) {
      const f = make('div', 'ytp-fair');
      f.innerHTML = SVG.leaf;
      // (only the board's link pays a share: with more to buy, say which button)
      f.append(make('span', '', p.more.length ? T('Buy the board with the Board button and a fair share of the sale goes to me — that keeps PopkaStudio free')
        : T('Buy it through this link and a fair share of the sale goes to me — that keeps PopkaStudio free')));
      txt.append(f);
    }
    act.append(...acts);
    li.append(make('span', 'ytp-n', String(steps.length + 1)), txt, act);
    steps.push(li);
  };
  // a part's line: "Case · Wall stand (IKEA SKÅDIS)"
  const named = (list) => list.map((m) => m.note ? `${T(m.name)} (${T(m.note)})` : T(m.name)).join(' · ');
  if (p.buy) step(p.more.length ? T('Buy the parts') : 'Buy the board', [`${b.maker || ''} ${b.title || b.name}`.trim(), ...(p.more.length ? [named(p.more)] : [])].join(' · '),
    [ytLink((p.more.length ? T('Board') : T('Buy')) + ' ' + SVG.out, p.buy), ...p.more.map((m) => ytLink(`${m.name} ${SVG.out}`, m.url))], false, true);
  if (p.models.length) step('Print the case', p.models.some((m) => m.note) ? named(p.models) : p.models.length === 1 ? 'A 3D model' : RU ? T('{0} 3D models', p.models.length) : `${['', '', 'Two', 'Three', 'Four'][p.models.length] || p.models.length} 3D models`, p.models.map((m) => {
    if (m.url) return ytLink(`${m.name} ${SVG.out}`, m.url);
    const s = make('span', 'ytp-btn', m.name + ' ');
    s.append(make('span', 'ytp-soon', 'soon'));
    return s;
  }));
  const open = make('button', 'ytp-btn pri');
  open.innerHTML = SVG.load + 'Open project';
  open.onclick = async () => { if (await use('/api/youtube', p, open)) refresh(); };
  step('Load the firmware', 'My build, ready to go. Move or remove things, then Load', [open], true);
  if (p.app) step('Get the iPhone app', 'The weather and the time over Bluetooth', [ytLink(SVG.apple + ' How to', IPHONE_APP)]);
  // the last step: the video (no link yet — "soon"), a like and the channel
  let watch;
  const WATCH = RU ? T('Watch the video') : 'Watch';  // (not the word alone: "Watch" is the watch elsewhere)
  if (p.video) watch = ytLink('<i class="yt-mark" aria-hidden="true"></i>' + WATCH, v.href);
  else watch = make('span', 'ytp-btn', WATCH + ' '), watch.append(make('span', 'ytp-soon', 'soon'));
  step('Watch, like, subscribe', 'The full build on YouTube — a like and a subscribe help a lot', [watch, ytLink('Subscribe', SUBSCRIBE, ' yt')]);
  $('ytp-steps').replaceChildren(...steps);
  const r = $('ytp-scr').parentElement;
  if (/^#[0-9a-f]{6}$/i.test(p.color)) r.style.setProperty('--c', p.color); else r.style.removeProperty('--c');
  const scr = $('ytp-scr');
  scr.style.aspectRatio = `${w} / ${h}`;
  scr.style.width = `min(82%, ${Math.round(300 * w / h)}px)`;
  scr.style.borderRadius = b.shape === 'round' ? '50%' : b.corner ? cornerCss(w, h, b.corner) : '5%';
  scr.replaceChildren(...(p.screen ? [Object.assign(new Image(), { alt: '', draggable: false, src: `/api/youtube/pic?p=${p.id}&f=screen&v=${p.screen}` })] : []));
  $('ytp-has').textContent = p.has.map((x) => T(x)).join(' · ');
  open.focus({ preventScroll: true });
}

function renderYt() {
  $('start-tabs').hidden = !yt.length;
  if (!yt.length) return setTab('boards');
  if (!yt.some((p) => p.board === ytBoard)) ytBoard = null;
  const row = (id, pic, text, n) => {
    const el = make('button', 'brow' + (id === ytBoard ? ' picked' : ''));
    el.setAttribute('aria-pressed', String(id === ytBoard));
    el.append(pic, text, make('span', 'cnt', n));
    el.onclick = () => { ytBoard = id, renderYt(); };
    return el;
  };
  const all = make('span', 'pic all'), allName = make('span', 'names');
  all.innerHTML = '<svg viewBox="0 0 16 16" aria-hidden="true"><rect x="2.5" y="2.5" width="4.5" height="4.5" rx="1"/><rect x="9" y="2.5" width="4.5" height="4.5" rx="1"/><rect x="2.5" y="9" width="4.5" height="4.5" rx="1"/><rect x="9" y="9" width="4.5" height="4.5" rx="1"/></svg>';
  allName.append(make('span', 'bname', 'All projects'));
  const heads = yt.filter((p) => ytKin(p)[0] === p);  // (All: a card a project, whatever boards it is built for)
  $('yt-rail').replaceChildren(row(null, all, allName, heads.length), ...boards.filter((b) => yt.some((p) => p.board === b.id)).map((b) => {
    const pic = make('span', 'pic');
    pic.append(picture(b, 'mini'));
    return row(b.id, pic, names(b), yt.filter((p) => p.board === b.id).length);
  }));
  $('yt-grid').replaceChildren(...(ytBoard ? yt.filter((p) => p.board === ytBoard).map((p) => ytCard(p)) : heads.map((p) => ytCard(p, ytKin(p)))));
}

// A ready project (YouTube's, development/'s) opened: one's own copy of it → what went wrong ('' — nothing)
async function use(url, p, el) {
  let bad = '';
  el.classList.add('busy');
  try {
    const r = await fetch(url, { method: 'POST', body: JSON.stringify({ use: p.id }) });
    const j = await r.json();
    if (!r.ok) throw new Error(j.error || r.status);
    projects = j.projects;
    await pick(j.id, j.fresh);
  } catch (e) { bad = e.message; }
  el.classList.remove('busy');
  return bad;
}

// ---------- Step 1: the boards on the left, the picked one and its projects on the right ----------
// One board is always picked: the open project's (showStart) — a click on another shows its projects at once
function renderBoards() {
  $('start-nboards').textContent = boards.length || '';
  $('start-rail').replaceChildren(...boards.map((b) => {
    const row = make('button', 'brow' + (b.id === board ? ' picked' : '') + (b.soon ? ' off' : ''));
    row.setAttribute('aria-pressed', String(b.id === board));
    const pic = make('span', 'pic');
    pic.append(picture(b, 'mini'));
    const n = projects.filter((p) => p.board === b.id && !p.yt).length + bigPieces(b.id).filter((p) => p.mine && p.form === 'screen').length;
    row.append(pic, names(b), b.soon ? make('span', 'soon', 'SOON') : make('span', 'cnt', n || ''));
    row.onclick = () => { if (board !== b.id) board = b.id, renderBoards(), renderProjects(); };
    return row;
  }));
}

// The picked board: its picture, what it is and has, and its projects — New first, then the newest
function renderProjects() {
  const b = current();
  if (!b) return;
  const pic = make('span', 'pic'), text = make('div', 'txt');
  pic.append(picture(b));
  text.append(names(b));
  if (b.about) text.append(make('p', 'about', b.about));
  if (b.has?.length) {
    const chips = make('div', 'chips');
    chips.append(...b.has.map((h) => make('span', 'chip', h)));
    text.append(chips);
  }
  $('start-board').replaceChildren(pic, text);
  const grid = $('start-grid'), watch = !!b.popkawatch && !b.soon;
  $('start-plab').hidden = $('start-dlab').hidden = $('start-dgrid').hidden = !!b.soon;
  $('start-wlab').hidden = $('start-wgrid').hidden = !watch;  // (PopkaWatch: a section of its own, below the projects)
  if (b.soon) return fill(grid, b), grid.replaceChildren(make('div', 'start-empty', 'This board is coming. Its projects open here once it is ready.'));
  $('start-nproj').textContent = mine().length || '';
  fill(grid, b, null, mine().map(projectTile));
  if (watch) $('start-nwatch').textContent = mine('popkawatch').length || '', fill($('start-wgrid'), b, 'popkawatch', mine('popkawatch').map(projectTile));
  $('start-ndev').textContent = made().length || '';
  fill($('start-dgrid'), b, 'screen', made().sort((p, q) => q.edited - p.edited).map(madeTile));
}

// One section's grid: New (a project of that kind, a whole screen), then what there is, the newest first
function fill(grid, b, k, tiles) {
  grid.dataset.shape = b.shape;
  grid.style.setProperty('--th-ratio', `${b.w} / ${b.h}`);  // (New in the board's shape — one used either way up: as it was)
  grid.classList.toggle('oneway', !b.orientations);
  if (b.soon) return;
  const add = make('button', 'ptile new');
  add.innerHTML = `<span class="th plus">${ICON.plus}</span><span class="nm">New</span><span class="when">&nbsp;</span>`;
  add.onclick = () => go(2, false, k);
  grid.replaceChildren(add, ...tiles);
}

// ---------- A project being opened ----------
// From the click till the editor shows it, the window says so: a bar at its bottom (whatever tab or step is there) and a
// ring round the project's tile. It may take long: the preview's engine is built first when the firmware is newer
// (studio.py, ~15–45 s, once) — after 3 s the bar says that, with the seconds. Another board's project loads the page
// again: the bar is there from its first moment (index.html), the seconds go on. Before 24 Dec 2026 the click waited for
// the editor without a word; only the reloaded page had the ring.
let opening = null, openingTick = 0, picking = 0;  // (picking — the number of the last pick: an earlier one still waiting gives way)
const WAIT = 'popka.wait';  // (sessionStorage: {name, at} over the reload)

function showOpening(pid, name, at = Date.now()) {
  opening = pid;
  clearInterval(openingTick);
  const bar = $('start-opening'), say = () => {
    const s = Math.floor((Date.now() - at) / 1000);
    bar.children[2].textContent = s < 3 ? T('Opening…') : T('Preparing the preview… {0} s', s);
  };
  bar.classList.remove('bad'), (bar.hidden = false);
  bar.children[1].textContent = name || '';
  say(), (openingTick = setInterval(say, 250));
  markOpening();
}
function endOpening() {
  opening = null;
  clearInterval(openingTick);
  $('start-opening').hidden = true;
  markOpening();
}
// It did not open: why, in the bar
let dead = '';  // (the editor itself did not start: any project picked later says it at once)
export function openingFailed(text, all = false) {
  if (all) dead = text;
  if (!opening) return;
  endOpening();
  const bar = $('start-opening');
  bar.classList.add('bad'), (bar.hidden = false);
  bar.children[2].textContent = text;
}
function markOpening() {  // (in place: a name being written stays)
  for (const el of document.querySelectorAll('.ptile[data-pid]')) {
    const on = el.dataset.pid === opening;
    el.classList.toggle('opening', on);
    el.querySelector('.when').textContent = on ? T('Opening…') : ago(Number(el.dataset.edited));
  }
}

// A project: a click opens it; kept for good (PopkaMaps: studio.py "fixed") — no new name, no bin
const projectTile = (p) => tile({
  pid: p.id, name: p.name, edited: p.edited, pic: p.pic || (p.thumb && thumbUrl(p)), way: p.orientation, cur: opened && !wholeOpen() && p.id === state.pid,
  open: () => pick(p.id), ...(!p.fixed && { rename: (name) => rename(p, name), remove: () => remove(p) }),
});
// What is in Development: a whole screen — its page; a ready project — the project itself, its author's, or one's own copy
function madeTile(p) {
  const name = pieceName(p), pic = p.pictured && `/api/pieces/pic?id=${p.id}&v=${p.pictured}`, q = p.of && projects.find((x) => x.id === p.of);
  if (q) return projectTile({ ...q, name, pic, fixed: true });
  const el = tile({
    name, edited: p.edited, pic, way: p.way || current().orientation, cur: wholeOpen()?.id === p.id,
    open: async () => {
      if (p.form === 'screen') return openScreen(p);
      const bad = await use('/api/pieces', p, el);
      if (bad) el.classList.add('bad'), (el.title = T(bad));
    },
    ...(p.mine && { rename: (to) => piece(renamePiece(p.id, to)), remove: () => piece(deletePiece(p.id)) }),
  });
  if (p.error) el.classList.add('bad'), (el.title = T(p.error));
  return el;
}

// t: {name, edited, pic — its picture's address, way — up, cur — the open one, pid — a project's, open(), rename(name), remove()}
function tile(t) {
  const el = document.createElement('div');
  el.className = 'ptile' + (t.cur ? ' cur' : '') + (t.pid && t.pid === opening ? ' opening' : '');
  if (t.pid) el.dataset.pid = t.pid, el.dataset.edited = t.edited;
  // A rectangular board's picture in its own shape (a board used either way up: in this project's)
  const b = current(), pw = b?.orientations?.[t.way];
  if (b?.shape === 'rect') el.style.setProperty('--th-ratio', `${pw?.w || b.w} / ${pw?.h || b.h}`), el.classList.add('shaped');
  if (b?.corner) el.style.setProperty('--th-r', cornerCss(pw?.w || b.w, pw?.h || b.h, b.corner));  // (its glass's corners)
  el.tabIndex = 0;
  el.innerHTML = `<span class="ring">${t.pic ? `<img class="th" alt="" draggable="false" src="${t.pic}">` : '<span class="th ini"></span>'}
    ${!t.rename ? '' : `<button class="pen" title="Rename" aria-label="Rename">${ICON.pen}</button>
    <button class="trash" title="Delete" aria-label="Delete">${ICON.trash}</button>`}</span>
    <span class="nm" translate="no"></span><span class="when">${t.pid && t.pid === opening ? T('Opening…') : ago(t.edited)}</span>`;
  const nm = el.querySelector('.nm');
  nm.textContent = t.name;
  const ini = el.querySelector('.ini');  // (no picture yet — made when it is opened: its first letter)
  if (ini) ini.textContent = t.name.slice(0, 1).toUpperCase();
  el.onclick = (e) => { if (!e.target.closest('.trash, .pen, input')) t.open(); };
  el.onkeydown = (e) => { if (e.key === 'Enter' && e.target === el) t.open(); };
  if (!t.rename) return el;
  // A new name: the pen, or a double click on the name (Enter or leaving it keeps it, Esc — the old one)
  nm.onclick = (e) => e.stopPropagation();
  nm.ondblclick = el.querySelector('.pen').onclick = (e) => {
    e.stopPropagation();
    if (el.querySelector('.nm-edit')) return;
    const input = Object.assign(document.createElement('input'), { value: t.name, maxLength: 40, className: 'nm-edit' });
    nm.replaceWith(input);
    input.focus(), input.select();
    let done = false;
    const finish = (keep) => {
      if (done) return;
      done = true;
      const name = input.value.trim().replace(/\s+/g, ' ');
      if (keep && name && name !== t.name) t.rename(name);
      else input.replaceWith(nm);
    };
    input.onkeydown = (k) => { k.stopPropagation(); if (k.key === 'Enter') finish(true); if (k.key === 'Escape') finish(false); };
    input.onblur = () => finish(true);
  };
  // Delete: a click makes the bin red, a second one deletes (to projects/.trash, development/.trash); away from the circle — nothing
  const bin = el.querySelector('.trash');
  bin.onclick = (e) => {
    e.stopPropagation();
    if (!bin.classList.contains('armed')) return bin.classList.add('armed'), (bin.title = 'Delete — click again');
    t.remove();
  };
  el.onmouseleave = () => { bin.classList.remove('armed'), (bin.title = 'Delete'); };
  return el;
}

// The step shown: slid to (instant — put there at once: the window opening); to the new project's step — of which kind
function go(n, instant = false, k = null) {
  if (n > 1 && (!current() || current().soon)) return;
  const win = $('start-win');
  if (instant) win.classList.add('instant');
  win.dataset.step = n;
  if (instant) win.getBoundingClientRect(), win.classList.remove('instant');
  if (n === 2) {  // the name: the first free Project N (PopkaWatch N, Screen N), picked so typing replaces it
    kind = k;
    const watch = kind === 'popkawatch', screen = kind === 'screen', base = watch ? 'PopkaWatch' : T(screen ? 'Screen' : 'Project');
    $('start-ttl').textContent = watch ? 'New PopkaWatch' : screen ? 'New screen' : 'New project';
    $('start-newbox').classList.toggle('watch', watch);
    $('start-bad').hidden = true;
    const taken = new Set(screen ? pieces().flatMap((p) => [p.name, pieceName(p)]) : projects.map((p) => p.name));
    let i = 1;
    while (taken.has(`${base} ${i}`)) i++;
    const input = $('start-name');
    input.value = `${base} ${i}`;
    input.focus({ preventScroll: true }), input.select();
    renderWays();
  }
}

// Step 2, a board used either way up: which way this project's screen is (picked once, here). A PopkaWatch — only its
// passport's "popkawatch" ways (Vertical, Horizontal: turned 180° later, inside the project); a plain project, a whole
// screen — every way but the ones only a PopkaWatch has
function renderWays() {
  const all = current()?.orientations, box = $('start-ways');
  const pw = kind === 'popkawatch' && current()?.popkawatch?.ways;
  const ways = !all ? null : pw ? Object.fromEntries(Object.entries(pw).map(([key, v]) => [key, { ...all[key], name: v.name }]))
    : Object.fromEntries(Object.entries(all).filter(([, w]) => !w.kind));
  box.hidden = !ways;
  if (!ways) return (way = null);
  if (!ways[way]) way = current().orientation in ways ? current().orientation : Object.keys(ways)[0];
  box.replaceChildren(...Object.entries(ways).map(([key, w]) => {
    const el = document.createElement('button');
    el.type = 'button';
    el.className = 'way' + (key === way ? ' picked' : '');
    const pic = document.createElement('i');
    pic.style.aspectRatio = `${w.w || current().w} / ${w.h || current().h}`;
    if (current().corner) pic.style.borderRadius = cornerCss(w.w || current().w, w.h || current().h, current().corner);
    const nm = document.createElement('b'), sub = document.createElement('span');
    nm.textContent = wayName(w.name || key), sub.textContent = w.sub || '';
    el.append(pic, nm, sub);
    el.onclick = () => { way = key, renderWays(); };
    return el;
  }));
}
const step = () => Number($('start-win').dataset.step);

// ---------- What the buttons do (studio.py: /api/projects) ----------
async function api(body) {
  const r = await fetch('/api/projects', { method: 'POST', body: JSON.stringify(body) });
  const j = await r.json();
  if (!r.ok) throw new Error(j.error || r.status);
  projects = j.projects;
  return j;
}

async function refresh() {
  try {
    if (!boards.length) boards = (await (await fetch('/api/boards', { cache: 'no-store' })).json()).boards;
    projects = (await (await fetch('/api/projects', { cache: 'no-store' })).json()).projects;
    yt = (await (await fetch('/api/youtube', { cache: 'no-store' })).json()).projects.filter((p) => boards.some((b) => b.id === p.board && !b.soon));
  } catch (e) { /* studio.py is not running: what was there stays */ }
  if (await loadPieces()) tellPieces();
  // A board is always picked: the one picked before, else the open project's, else this page's, else the first
  if (!boards.some((b) => b.id === board)) {
    const cur = projects.find((p) => p.id === state.pid);
    board = [cur?.board, BOARD.id].find((id) => boards.some((b) => b.id === id && !b.soon)) || boards.find((b) => !b.soon)?.id || null;
  }
  renderBoards();
  renderProjects();
  renderYt();
}

async function create() {
  const name = $('start-name').value.trim().replace(/\s+/g, ' ');
  if (!name) return $('start-name').focus();
  if (creating) return;  // (Enter twice, a double click: one project)
  creating = true, ($('start-bad').hidden = true);
  try {
    if (kind === 'screen') openScreen(pieceOf(await newScreen(name, board, way)));
    else {
      const { id } = await api({ board, name, ...(way && { orientation: way }), ...(kind && { kind }) });
      await pick(id, true);
    }
  } catch (e) {  // (no room on the disk, no studio.py)
    $('start-bad').hidden = false, ($('start-bad').textContent = T`Not made: ${e.message}`);
  } finally {
    creating = false;
  }
}
let creating = false;

async function rename(p, name) {
  if (opened && p.id === state.pid) {  // the open one: through the editor, so its next save keeps the name
    change((q) => { q.name = name; });
    p.name = name;
  } else {
    await api({ rename: p.id, name });
  }
  renderProjects();
  showName();
}

// The open one deleted: the newest other one of this board opens; none left — no project is open, the list stays with New alone
// (before 6 Nov 2026 a new one was made at once: it took the free name "Project 1" and the same id — the project looked
// as if it had not gone)
async function remove(p) {
  await api({ delete: p.id });
  if (p.id === state.pid) {
    const next = projects.find((q) => q.board === BOARD.id && (q.orientation || null) === WAY);  // (this page's board and way up)
    if (next) {
      await openProject(next.id);
      if (opened) onOpen?.();
    } else closeProject(), (opened = false);
  }
  renderBoards();  // (its board's count)
  renderProjects();
}

// ---------- Whole screens (development/: pieces.js): each on its page, over the editor (whole.js) ----------
// The one open when the page was closed — its board is the one picked the next time, and an update comes back to it
const LAST = 'popka.whole';
function lastScreen() {
  try { return JSON.parse(localStorage.getItem(LAST)) || null; } catch (e) { return null; }
}
function openScreen(p, b = current()) {
  openWhole(p, b);
  try { localStorage.setItem(LAST, JSON.stringify({ id: p.id, board: b.id })); } catch (e) { /* no storage */ }
  hideStart();
}
function leaveScreen() {
  try { localStorage.removeItem(LAST); } catch (e) { /* no storage */ }
  closeWhole(), showName();
}
// A new name, the bin: studio.py's list after it
async function piece(done) {
  await done.catch(() => loadPieces());  // (its passport can't be read now, its folder is gone: as it is)
  const w = wholeOpen();
  if (w && !pieceOf(w.id)) leaveScreen();
  tellPieces(), renderBoards(), renderProjects();
}

// fresh — a project just made: the editor opens it in Edit (its watch face in the middle), whatever mode was on
async function pick(pid, fresh = false) {
  const that = projects.find((p) => p.id === pid), other_board = that?.board, turn = ++picking;
  if (pid !== opening) showOpening(pid, that?.name);
  // the page serves one board, one way up: back for this project, for that board
  if (other_board && (other_board !== BOARD.id || (that.orientation || null) !== WAY)) {
    if (!(await saveAndRemember(pid))) return endOpening(), refresh();
    if (turn !== picking) return;
    try {
      sessionStorage.setItem('popka.opening', fresh ? 'fresh' : 'open'), localStorage.removeItem(LAST);
      sessionStorage.setItem(WAIT, JSON.stringify({ name: that.name, at: Date.now() }));
    } catch (e) { /* the start window then */ }
    return location.reload();
  }
  if (dead) return openingFailed(dead);
  await ready;  // (the editor still being built behind: the project it loads first, then this one)
  if (turn !== picking) return;  // (another one was picked meanwhile)
  const other = pid !== state.pid;  // (asked before opening it: then state.pid is this one)
  if (other && !(await openProject(pid).catch(() => false))) {
    if (turn === picking) openingFailed(T('Could not open the project'));
    return refresh();
  }
  if (turn !== picking) return;
  endOpening();
  leaveScreen();
  if (other || !opened || fresh) onOpen?.(fresh, other);
  opened = true;
  showName();
  hideStart();
}

// At the boards and projects, the open one's board picked: the whole screen's, the project's (this page's)
export function showStart(b = wholeOpen()?.b.id || BOARD.id) {
  board = b;
  go(1, true);
  $('start').classList.add('on');
  $('start').setAttribute('aria-hidden', 'false');
  refresh();
}

export const startOpen = () => $('start').classList.contains('on');

export function hideStart() {
  if (!opened && !wholeOpen()) return;  // (at the start: something has to be picked)
  $('start').classList.remove('on');
  $('start').setAttribute('aria-hidden', 'true');
}

// The open project's name at the top left, after PopkaStudio
function showName() {
  if (state.project && !wholeOpen()) $('proj-name').textContent = projectName();
}

// open — what the editor does once a project is open (the view fitted to it); built — the editor is ready
export function initStart(open, built) {
  onOpen = open, ready = built;
  onOpenScreen((p) => openScreen(p, boards.find((b) => b.id === BOARD.id) || BOARD));  // (its tile in the editor's menu)
  initWhole(() => { leaveScreen(), showStart(); });  // (its folder is gone)
  // Something in development/ was made, changed, taken away: the tiles, the counts (not under a name being written)
  onPieces(({ list }) => {
    if (list && startOpen() && boards.length && !$('start').querySelector('.nm-edit, .trash.armed')) renderBoards(), renderProjects();
  });
  $('brand').onclick = $('proj-name').onclick = () => showStart();
  $('start-back').onclick = () => go(1);
  $('start-tabs').onclick = (e) => { const b = e.target.closest('[data-tab]'); if (b) setTab(b.dataset.tab); };
  // The coin: About's own menu of the three services, under it; a click elsewhere, a pick or Esc closes it
  for (const [c, m] of MENUS) {
    $(m).innerHTML = $('about-menu').innerHTML;
    $(c).onclick = () => ytMenu($(m).hidden, c);
    $(m).onclick = (e) => { if (e.target.closest('a')) ytMenu(false); };
  }
  // The corner bar (links + EN · RU, and the update heart when it shows): the heads beside it keep clear of its width
  const corner = document.querySelector('.start-corner');
  new ResizeObserver(() => $('start').style.setProperty('--corner-w', `${corner.offsetWidth + 16}px`)).observe(corner);
  $('start').addEventListener('pointerdown', (e) => { if (ytMenuOpen()&& !e.target.closest('#yt-chip, #yt-menu, #ytp-chip, #ytp-menu')) ytMenu(false); });
  $('ytp-back').onclick = () => ytPage(null);
  $('start-create').onclick = create;
  $('start-name').setAttribute('aria-label', T('Name'));  // (an input: i18n.js leaves it, so here)
  $('start-name').onkeydown = (e) => {
    if (e.key === 'Enter') e.preventDefault(), create();
    if (e.key === 'Escape') e.preventDefault(), e.stopPropagation(), go(1);
  };
  $('start').addEventListener('pointerdown', (e) => { if (e.target === $('start')) hideStart(); });
  document.addEventListener('keydown', (e) => {  // (the editor's own keys wait while it is open: startOpen)
    if (!startOpen() || e.target.closest?.('input')) return;
    if (e.key === 'Escape') ytMenuOpen() ? ytMenu(false) : !$('yt-page').hidden ? ytPage(null) : step() === 2 ? go(1) : hideStart();
  });
  let resumed = null;  // (reloaded for another board's project: straight into it)
  try { resumed = sessionStorage.getItem('popka.opening'), sessionStorage.removeItem('popka.opening'); } catch (e) { /* no storage */ }
  if (resumed) {
    let pid = null, wait = {};
    try { pid = localStorage.getItem('popka.project'), (wait = JSON.parse(sessionStorage.getItem(WAIT)) || {}), sessionStorage.removeItem(WAIT); } catch (e) { /* no storage */ }
    const turn = ++picking;
    showOpening(pid || 'last', wait.name, wait.at);
    showStart();  // (filled now — not only once the editor is built)
    ready.then(async () => {
      if (turn !== picking) return;  // (another one was picked meanwhile: pick)
      await refresh();
      if (turn !== picking) return;
      if (!state.pid) endOpening();
      return state.pid ? pick(state.pid, resumed === 'fresh') : showStart();
    });
  }
  else if (justUpdated()) {  // (back from an update: the same screen, the same project)
    const last = lastScreen();
    if (last) refresh().then(() => {
      const p = pieceOf(last.id), b = boards.find((x) => x.id === last.board);
      p && b ? openScreen(p, b) : showStart();
    });
    else ready.then(() => (state.pid ? pick(state.pid) : showStart()));
  } else showStart(lastScreen()?.board);  // (the user's word, 11 Dec 2026: the studio opens at the start window, not straight into the last project)
}

// ---------- The project's picture: its watch face, a while after a save (once its fonts are all there; not with the
// quick settings panel over it: it is open while it is selected) ----------
let thumbTimer = 0;
export function thumbSoon(stage, ms = 2000, tries = 10) {
  clearTimeout(thumbTimer);
  thumbTimer = setTimeout(() => {
    const t = stage.tiles.get(home().id), pid = state.pid;
    if (t && t.engine.M && !t.engine.shown) t.engine.drawNow();  // (the face out of sight: its picture made now)
    if (!t || !t.engine.M || t.engine.shadeOpen || [...engines].some((e) => e.busy)) return tries > 0 && thumbSoon(stage, 1000, tries - 1);
    const c = document.createElement('canvas');
    c.width = 280, c.height = Math.round((280 * TH) / TW);
    const g = c.getContext('2d');
    g.imageSmoothingQuality = 'high';
    g.drawImage(t.canvas, 0, 0, c.width, c.height);
    c.toBlob((png) => {
      if (png && pid === state.pid && screens().length) fetch(`/api/thumb?p=${pid}`, { method: 'PUT', body: png }).catch(() => {});
    }, 'image/png');
  }, ms);
}
on((what) => {
  if (what === 'gone') opened = false, !wholeOpen() && showStart();  // (the open project deleted in another window: the projects)
  if (what === 'saved' && window.popka?.stage) thumbSoon(window.popka.stage);
  if (what === 'project') showName();  // (opened, renamed here or in another window)
});
