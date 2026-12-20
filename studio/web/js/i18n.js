// i18n.js — the studio's language: English (as written in the code) or Russian. The choice is kept in localStorage
// ('popka.lang') and switched on the start window (top right, next to the update heart); switching reloads the page.
//
// Two ways a text gets translated:
//  1. In the code: T('Battery'), T('{0} of {1}', a, b), or the tag T`${name}: the watch face` (its key is the static
//     parts joined with {0}, {1}…). Use it for texts put together from pieces and for canvas text.
//  2. On the page: every text node and the title / aria-label / placeholder attributes are looked up as they appear
//     (a MutationObserver) — an exact match of the trimmed text, then the PATTERNS. So plain texts in HTML, in the
//     catalogs (state.js) and in the board passports need no code change, only a line in a dictionary.
// Dictionaries: js/i18n/ru-*.js, each `export default { 'English': 'Русский', … }`; a value may be a function of the
// pieces ({0}, {1}… as arguments) — for plural forms (see plural). Patterns: `export const patterns = [[/re/, 'repl'], …]`.
// An element with translate="no" (and all inside it) is left as it is.
import ui, { patterns as uiP } from './i18n/ru-ui.js';
import panels, { patterns as panelsP } from './i18n/ru-panels.js';
import catalog, { patterns as catalogP } from './i18n/ru-state.js';
import data, { patterns as dataP } from './i18n/ru-data.js';
import made, { patterns as madeP } from './i18n/ru-pieces.js';

const KEY = 'popka.lang';
export const LANG = (() => { try { return localStorage.getItem(KEY) === 'ru' ? 'ru' : 'en'; } catch { return 'en'; } })();
export const RU = LANG === 'ru';

const DICT = new Map();
const PATTERNS = [];
if (RU) {
  for (const d of [data, made, catalog, panels, ui]) for (const k in d) DICT.set(k, d[k]);  // (later ones win)
  for (const p of [uiP, panelsP, catalogP, dataP, madeP]) if (p) PATTERNS.push(...p);
}

// Words that come while the page lives (a piece's own Russian name: pieces.js) — none of the dictionaries' is changed
export function learn(d) {
  if (RU) for (const k in d) if (!DICT.has(k)) DICT.set(k, d[k]);
}

// Russian plural: plural(5, 'проект', 'проекта', 'проектов') → 'проектов'
export function plural(n, one, few, many) {
  const a = Math.abs(n) % 100, b = a % 10;
  if (a > 10 && a < 20) return many;
  if (b === 1) return one;
  if (b >= 2 && b <= 4) return few;
  return many;
}

// When something was changed (seconds): Now, 5 min ago, 3 h ago, Yesterday, 2 Nov
export function ago(t) {
  const s = Date.now() / 1000 - t, d = new Date(t * 1000), today = new Date();
  if (s < 60) return T('Now');
  if (s < 3600) return T`${Math.floor(s / 60)} min ago`;
  if (d.toDateString() === today.toDateString()) return T`${Math.floor(s / 3600)} h ago`;
  if (new Date(today - 864e5).toDateString() === d.toDateString()) return T('Yesterday');
  return d.toLocaleDateString(RU ? 'ru-RU' : 'en-GB', { day: 'numeric', month: 'short', ...(d.getFullYear() !== today.getFullYear() && { year: 'numeric' }) });
}

const fill = (v, args) => typeof v === 'function' ? v(...args) : v.replace(/\{(\d+)\}/g, (m, i) => (args[i] ?? m));

// Which way up a screen stands, by its passport's name: "Tall" elsewhere is a clock's look ("Высокие": ru-state.js)
export const wayName = (name) => (RU && data[name]) || T(name);

// T('text'), T('text {0}', a), T`text ${a}`
export function T(s, ...args) {
  if (Array.isArray(s) && s.raw) {  // a tagged template
    const key = s.reduce((acc, part, i) => acc + (i ? `{${i - 1}}` : '') + part, '');
    if (!RU) return s.reduce((acc, part, i) => acc + (i ? String(args[i - 1]) : '') + part, '');
    return tr(key, args);
  }
  if (!RU) return args.length ? fill(String(s), args) : s;
  return tr(String(s), args);
}

function tr(key, args) {
  const v = DICT.get(key);
  if (v !== undefined) return fill(v, args.map((a) => (typeof a === 'string' ? word(a) : a)));
  const out = args.length ? fill(key, args) : key;
  return word(out);
}

// A whole text as it shows: an exact match, then the patterns; null — nothing to change
export function word(text) {
  if (!RU || !text) return text;
  const v = DICT.get(text);
  if (v !== undefined) return typeof v === 'function' ? v() : v;
  if (depth > 3) return text;
  depth++;
  try {
    for (const [re, rep] of PATTERNS) {
      if (!re.test(text)) continue;
      return text.replace(re, typeof rep !== 'function' ? rep : (match, ...rest) => {
        const k = rest.findIndex((x) => typeof x === 'number');  // (the groups end where the offset begins)
        const groups = rest.slice(0, k < 0 ? rest.length : k);
        return rep(match, ...groups.map((g) => (typeof g === 'string' && g !== text ? word(g) : g)));
      });
    }
  } finally { depth--; }
  return text;
}
let depth = 0;

// ---------- The page: text nodes and attributes as they appear ----------
const ATTRS = ['title', 'aria-label', 'placeholder', 'data-tip'];
const SKIP = new Set(['SCRIPT', 'STYLE', 'TEXTAREA', 'INPUT', 'CODE', 'PRE']);

function off(el) {
  for (let e = el; e && e.nodeType === 1; e = e.parentElement) {
    if (SKIP.has(e.tagName) || e.getAttribute('translate') === 'no' || e.isContentEditable) return true;
  }
  return false;
}

function textNode(n) {
  const s = n.nodeValue;
  if (!s || !/[A-Za-z]/.test(s)) return;
  const t = s.trim();
  if (!t || off(n.parentElement)) return;
  const r = word(t);
  if (r !== t) n.nodeValue = s.replace(t, r);
}

function attrs(el) {
  if (el.getAttribute('translate') === 'no') return;
  for (const a of ATTRS) {
    const v = el.getAttribute(a);
    if (!v || !/[A-Za-z]/.test(v)) continue;
    const r = word(v.trim());
    if (r !== v.trim()) el.setAttribute(a, r);
  }
}

function walk(root) {
  if (root.nodeType === 3) return textNode(root);
  if (root.nodeType !== 1) return;
  if (root.tagName === 'INPUT' || root.tagName === 'TEXTAREA') return attrs(root);  // (their attributes only, never the value)
  if (off(root)) return;
  attrs(root);
  root.querySelectorAll('input, textarea').forEach(attrs);
  const w = document.createTreeWalker(root, NodeFilter.SHOW_ELEMENT | NodeFilter.SHOW_TEXT, {
    acceptNode: (n) => (n.nodeType === 1 && (SKIP.has(n.tagName) || n.getAttribute('translate') === 'no' || n.isContentEditable)
      ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT),
  });
  for (let n = w.nextNode(); n; n = w.nextNode()) n.nodeType === 3 ? textNode(n) : attrs(n);
}

export function initI18n() {
  document.documentElement.lang = LANG;
  initSwitch();
  if (!RU) return;
  walk(document.body);
  new MutationObserver((list) => {
    for (const m of list) {
      if (m.type === 'childList') m.addedNodes.forEach(walk);
      else if (m.type === 'characterData') textNode(m.target);
      else if (m.type === 'attributes') attrs(m.target);
    }
  }).observe(document.body, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: ATTRS });
}

// The switch on the start window: EN · RU; a click keeps the choice and reloads the page
function initSwitch() {
  const sw = document.getElementById('lang-sw');
  if (!sw) return;
  for (const b of sw.querySelectorAll('button')) {
    const on = b.dataset.lang === LANG;
    b.classList.toggle('on', on);
    b.setAttribute('aria-checked', on);
    b.addEventListener('click', () => {
      if (b.dataset.lang === LANG) return;
      try { localStorage.setItem(KEY, b.dataset.lang); } catch {}
      location.reload();
    });
  }
}
