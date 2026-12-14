// wlink.h — Watch: the room receiver's watch (the square 4B). 9 Dec 2026, the user: "a button on the board itself, in
// the gallery — Find watch: tap it, the right watch is found, tap Connect and the board is linked to it", without
// touching the watch's firmware. web/mockups/square-watch-pair.html, take 1 (pills):
//   nothing kept — a dim watch, "No watch yet", the button Find watch;
//   the search  — the watches heard (receiver.h rx_list: their Presence beacon) slide in as pills, strongest first: the
//                 address's last 4, the battery, the signal, each its own Connect; "Listening…" while it runs; Stop /
//                 Search again under them;
//   kept        — one big card: the watch, Connected (heard within 40 s) or Away, its battery and signal, when it was
//                 heard; Forget (a second tap within 3 s does it) and Find again.
// "Connect" keeps the watch's address (receiver.h rx_bind, in NVS): from then on only its packets say who is home and
// carry the vacuum. The watch knows nothing of it — the board only listens.
// A layer of a screen of its own (FL_WLINK), as Phone: the editor adds its card to the gallery when System → Receiver
// is turned on. The page's engine runs a made-up air (three watches heard one after another).
// Included from settings.h (before receiver.h — its functions are named here first).
#pragma once

#ifndef RX_WATCH_T
#define RX_WATCH_T
struct RxWatch {  // a watch for the screen: its address, signal, battery % (−1 — not told), its last packet's age
  uint8_t mac[6];
  int8_t rssi;
  int8_t pct;
  int32_t age_ms;
};
#endif

#ifdef __EMSCRIPTEN__
// ---------- the page: a made-up air ----------
static const uint8_t WLD_MAC[3][6] = {{0xC4, 0x87, 0x78, 0x8D, 0xBD, 0x44}, {0x1A, 0x3F, 0xD8, 0x3F, 0x1F, 0xB8},
                                      {0xE0, 0xD2, 0x0A, 0xF6, 0xE8, 0x5A}};
static const int8_t WLD_RSSI[3] = {-47, -68, -82}, WLD_PCT[3] = {78, 41, 92};
static const uint16_t WLD_AT[3] = {700, 1600, 2600};  // heard so long after the search began, ms
static uint32_t wld_find_t0, wld_find_end;
static int wld_kept = -1;
static uint32_t wld_kept_t0;
static bool rx_air() { return true; }
static void rx_find() { wld_find_t0 = halo_ms(), wld_find_end = wld_find_t0 + 12000; }
static void rx_find_stop() { wld_find_end = 0; }
static int rx_find_left_ms() { return wld_find_end && (int32_t)(wld_find_end - halo_ms()) > 0 ? (int)(wld_find_end - halo_ms()) : 0; }
static int rx_list(RxWatch *out, int max) {
  if (!wld_find_t0) return 0;
  int n = 0;
  for (int i = 0; i < 3 && n < max; i++)
    if (halo_ms() - wld_find_t0 >= WLD_AT[i]) {
      RxWatch &w = out[n++];
      memcpy(w.mac, WLD_MAC[i], 6), w.rssi = WLD_RSSI[i], w.pct = WLD_PCT[i], w.age_ms = (halo_ms() / 1000) % 3 * 1000;
    }
  return n;
}
static void rx_bind(const uint8_t *mac) {
  for (int i = 0; i < 3; i++)
    if (!memcmp(mac, WLD_MAC[i], 6)) wld_kept = i, wld_kept_t0 = halo_ms();
  wld_find_end = 0;
}
static void rx_forget() { wld_kept = -1, wld_find_t0 = 0; }
static bool rx_kept_watch(RxWatch *w) {
  if (wld_kept < 0) return false;
  memcpy(w->mac, WLD_MAC[wld_kept], 6), w->rssi = WLD_RSSI[wld_kept], w->pct = WLD_PCT[wld_kept];
  w->age_ms = 1000 + (halo_ms() - wld_kept_t0) % 3000 / 1000 * 1000;
  return true;
}
#else
static bool rx_air();
static void rx_find();
static void rx_find_stop();
static int rx_find_left_ms();
static int rx_list(RxWatch *out, int max);
static void rx_bind(const uint8_t *mac);
static void rx_forget();
static bool rx_kept_watch(RxWatch *w);
#endif

// Its own fonts (studio.py WLINK_FONTS: only in a firmware with this layer)
extern const HaloFont gl_wl_t28, gl_wl_t22, gl_wl_t17, gl_wl_ic26;
#define WL_SEARCH "\xEF\x80\x82"  // Font Awesome's magnifying-glass (0xF002)

#define WL_BLUE 0x8FB6FF
#define WL_BLUE_INK 0x1B1B1F
#define WL_GREEN 0x6DD58C
#define WL_RED 0xFF8A80
#define WL_PILL 0x26292D
#define WL_BTN 0x3A3E44
#define WL_FAINT 0x5E5F64
#define WL_SCREEN 0x1B1B1F
#define WL_AWAY_MS 40000  // (receiver.h RX_AWAY_S)

#define WL_ROWS 3          // pills on the screen (the strongest)
#define WL_ROW_Y 96.0f     // the first pill's top
#define WL_ROW_DY 92.0f
#define WL_ROW_H 80.0f
#define WL_X 32.0f         // the pills' left edge, their width
#define WL_W 416.0f

#define WL_IT 88
static HaloItem *wl_it;  // (PSRAM: the board's internal memory is the receiver's Bluetooth's — 9 Dec 2026, 10 KB)
static int wl_n;
static HaloSpring wl_in;     // a state just shown: 0 → 1
static HaloSpringK K_WL;
static float wl_row_in[WL_ROWS];  // each pill sliding in: 0 → 1
static Press wl_press;
static int wl_armed = -1;    // the button under the finger (WB_*; -1 — none)
static bool wl_list;         // the search's list on screen (else: the kept watch, or "No watch yet")
static int wl_state = -1;    // what is on screen: 0 none, 1 the list, 2 kept
static uint32_t wl_sure_ms;  // Forget tapped once: till when the second tap does it
static float wl_spin;        // the spinner's turn
static float wl_mid_title, wl_mid_20, wl_mid_24, wl_mid_28, wl_mid_22, wl_mid_17, wl_mid_ic;
static RxWatch wl_l[WL_ROWS], wl_k;
static int wl_ln;
static char wl_name[WL_ROWS][24], wl_pct[WL_ROWS][8], wl_kname[24], wl_kline[80], wl_kpct[8], wl_kdbm[12], wl_head[40];  // (Russian: 2 bytes a letter)

enum { WB_FIND, WB_STOP, WB_AGAIN, WB_FORGET, WB_FIND2, WB_CONN0 };  // the buttons (WB_CONN0 + i — the i-th pill's)

static void wlink_build() {
#ifdef __EMSCRIPTEN__
  wl_it = new HaloItem[WL_IT]();
#else
  wl_it = (HaloItem *)heap_caps_calloc(WL_IT, sizeof(HaloItem), MALLOC_CAP_SPIRAM);
  if (!wl_it) wl_it = (HaloItem *)calloc(WL_IT, sizeof(HaloItem));
  for (int i = 0; i < WL_IT; i++) new (wl_it + i) HaloItem();
#endif
  K_WL = halo_spring(HALO_M3X_FAST);
  halo_spring_set(wl_in, 1);
  wl_mid_title = halo_text_mid(gl_title, "Watch");
  wl_mid_20 = halo_text_mid(gl_t20, "Not connected 0123456789");
  wl_mid_24 = halo_text_mid(gl_t24, "No watch yet");
  wl_mid_28 = halo_text_mid(gl_wl_t28, "PopkaWatch Find watch");
  wl_mid_22 = halo_text_mid(gl_wl_t22, "PopkaWatch 87C4 Connect");
  wl_mid_17 = halo_text_mid(gl_wl_t17, "Turn Presence on 78 %");
  wl_mid_ic = halo_text_mid(gl_wl_ic26, WL_SEARCH);
}

static void wlink_enter() {
  wl_armed = -1, wl_sure_ms = 0;
  RxWatch k;
  wl_list = rx_find_left_ms() > 0 || (!rx_kept_watch(&k) && rx_list(wl_l, WL_ROWS) > 0);
  wl_state = -1;
  halo_spring_set(wl_in, 1);
}

static void wl_addr(char *out, size_t n, const uint8_t *mac) {  // "PopkaWatch ··87C4" (the address's last 4, as on the watch)
  snprintf(out, n, "PopkaWatch \xC2\xB7\xC2\xB7%02X%02X", mac[1], mac[0]);
}
static void wl_ago(char *out, size_t n, int32_t ms) {
  if (ms < 0) snprintf(out, n, "%s", TR(FL_WLINK, "not heard yet", "ещё не слышно"));
  else if (ms < 60000) snprintf(out, n, TR(FL_WLINK, "heard %d s ago", "%d с назад"), (int)(ms / 1000) < 1 ? 1 : (int)(ms / 1000));
  else if (ms < 3600000) snprintf(out, n, TR(FL_WLINK, "heard %d min ago", "%d мин назад"), (int)(ms / 60000));
  else snprintf(out, n, TR(FL_WLINK, "heard %d h ago", "%d ч назад"), (int)(ms / 3600000));
}

// ---------- the buttons' places (the mockup's, 480 × 480) ----------
struct WlBox {
  float x, y, w, h;
};
static WlBox wl_box(int b) {
  if (b >= WB_CONN0) return {WL_X + 292, WL_ROW_Y + (b - WB_CONN0) * WL_ROW_DY + 16, 108, 48};
  switch (b) {
    case WB_FIND: return {90, 366, 300, 80};
    case WB_STOP:
    case WB_AGAIN: return {140, 400, 200, 56};
    case WB_FORGET: return {32, 376, 200, 72};
    default: return {248, 376, 200, 72};  // WB_FIND2
  }
}
static bool wl_hit(int b, float x, float y) {
  const WlBox r = wl_box(b);
  return x >= r.x - 6 && x <= r.x + r.w + 6 && y >= r.y - 8 && y <= r.y + r.h + 8;
}
// The buttons on screen now (in the state st)
static int wl_buttons(int st, int *out) {
  int n = 0;
  if (st == 0) out[n++] = WB_FIND;
  else if (st == 2) out[n++] = WB_FORGET, out[n++] = WB_FIND2;
  else {
    for (int i = 0; i < wl_ln; i++) out[n++] = WB_CONN0 + i;
    out[n++] = rx_find_left_ms() > 0 ? WB_STOP : WB_AGAIN;
  }
  return n;
}

static void wl_do(int b) {
  if (b == WB_FIND || b == WB_AGAIN || b == WB_FIND2) {
    rx_find(), wl_list = true, wl_sure_ms = 0;
    for (int i = 0; i < WL_ROWS; i++) wl_row_in[i] = 0;
  } else if (b == WB_STOP) {
    rx_find_stop();
  } else if (b == WB_FORGET) {
    if (wl_sure_ms) wl_sure_ms = 0, rx_forget(), wl_list = false;
    else wl_sure_ms = halo_ms() + 3000;
  } else if (b >= WB_CONN0 && b - WB_CONN0 < wl_ln) {
    rx_bind(wl_l[b - WB_CONN0].mac), wl_list = false;
  }
}

static void wlink_update(float dt) {
  HaloFinger &f = halo_finger;
  const bool kept = rx_kept_watch(&wl_k);
  wl_ln = wl_list ? rx_list(wl_l, WL_ROWS) : 0;
  const int st = wl_list ? 1 : kept ? 2 : 0;
  if (st != wl_state) {  // (the new state fades in)
    if (wl_state >= 0) halo_spring_set(wl_in, 0);
    wl_state = st, wl_armed = -1;
    for (int i = 0; i < WL_ROWS; i++) wl_row_in[i] = 0;
  }
  wl_in.target = 1;
  halo_spring_run(wl_in, K_WL, dt);
  for (int i = 0; i < WL_ROWS; i++) wl_row_in[i] = i < wl_ln ? fminf(1, wl_row_in[i] + dt / 0.45f) : 0;
  wl_spin += dt * 5;
  if (wl_spin > 6.2832f) wl_spin -= 6.2832f;
  if (wl_sure_ms && (int32_t)(halo_ms() - wl_sure_ms) > 0) wl_sure_ms = 0;
  int bs[WL_ROWS + 2];
  const int nb = wl_buttons(st, bs);
  if (f.pressed && !f.owner) {
    wl_armed = -1;
    for (int i = 0; i < nb; i++)
      if (wl_hit(bs[i], f.x0, f.y0)) wl_armed = bs[i];
  }
  if (f.dragging) wl_armed = -1;
  if (f.tap && wl_armed >= 0) wl_do(wl_armed);
  press_update(wl_press, wl_armed >= 0 && f.down, dt);
  if (!f.down && wl_press.s.x < 0.01f) wl_armed = -1;
}

// ---------- the items ----------
static HaloItem &wl_shape(int kind, float x, float y, float w, float h, float r, uint32_t c, float a = 1) {
  HaloItem &it = wl_it[wl_n++];
  it.kind = kind, it.x = x, it.y = y, it.w = w, it.h = h, it.r = r, it.scale = 1, it.color = c, it.alpha = a;
  it.on_black = true, it.on = nullptr;
  return it;
}
static HaloItem &wl_rect(float x, float y, float w, float h, float r, uint32_t c, float a = 1) {  // by its top-left
  return wl_shape(HI_RRECT, x + w / 2, y + h / 2, w, h, r, c, a);
}
static HaloItem &wl_text(const HaloFont &f, const char *s, float mid, int align, float x, float y, uint32_t c, const HaloItem *on,
                         float a = 1) {
  HaloItem &it = wl_it[wl_n++];
  gl_text_mid(it, f, s, mid, x, y, 1, c, a, on);
  it.align = align, it.on_black = on == &halo_black;
  return it;
}
static uint32_t wl_mix(uint32_t a, uint32_t b, float k) {
  uint32_t out = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    const float ca = (a >> sh) & 255, cb = (b >> sh) & 255;
    out |= (uint32_t)lroundf(ca + (cb - ca) * k) << sh;
  }
  return out;
}
// The 2.06 standing, drawn (the mockup's watchGlyph): straps, the body, its glass, the crown; lit — the time's bars.
// Colors are mixed toward black by a (they lie on black or on a pill — a dim color, not a blend)
static void wl_watch(float x, float y, float s, uint32_t col, uint32_t glass, bool lit, float a, uint32_t under = 0) {
  const uint32_t strap = wl_mix(under, col, 0.35f * a), body = wl_mix(under, col, a), gl = wl_mix(under, glass, a);
  wl_rect(x - 15 * s, y - 27 * s, 30 * s, 10 * s, 4 * s, strap);
  wl_rect(x - 15 * s, y + 17 * s, 30 * s, 10 * s, 4 * s, strap);
  wl_rect(x - 20 * s, y - 21 * s, 40 * s, 42 * s, 11 * s, body);
  wl_rect(x - 17 * s, y - 18 * s, 34 * s, 36 * s, 9 * s, gl);
  wl_rect(x + 19.5f * s, y - 6 * s, 3.5f * s, 9 * s, 1.5f * s, body);
  if (lit) {
    wl_rect(x - 9 * s, y - 2 * s, 18 * s, 4 * s, 2 * s, wl_mix(under, GL_TEXT, a));
    wl_rect(x - 6 * s, y + 5 * s, 12 * s, 2.5f * s, 1.2f * s, wl_mix(under, GL_DIM, a));
  }
}
static void wl_bars(float x, float y, int rssi, uint32_t col, float s, float a, uint32_t under) {  // x, y — bottom-left
  const int n = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    const float h = (6 + i * 5) * s;
    wl_rect(x + i * 7 * s, y - h, 4.5f * s, h, 2 * s, wl_mix(under, i < n ? col : 0x48494D, a));
  }
}
static void wl_battery(float x, float y, int pct, uint32_t col, float s, float a, uint32_t under) {  // x, y — left, middle
  const float w = 26 * s, h = 13 * s;
  wl_rect(x, y - h / 2, w, h, 3.5f * s, wl_mix(under, 0x4A4B50, a));
  wl_rect(x + w + 1.5f * s, y - 3 * s, 2.5f * s, 6 * s, 1.2f * s, wl_mix(under, 0x4A4B50, a));
  const float fw = fmaxf(2 * s, (w - 5 * s) * (pct < 0 ? 0 : pct) / 100.0f);
  wl_rect(x + 2.5f * s, y - h / 2 + 2.5f * s, fw, h - 5 * s, 2 * s, wl_mix(under, pct >= 0 && pct < 20 ? WL_RED : col, a));
}
// A pill button that shrinks a little under the finger
static void wl_button(int b, const char *label, const HaloFont &f, float mid, uint32_t bg, uint32_t ink, float a, bool icon = false) {
  const WlBox r = wl_box(b);
  const float pr = wl_armed == b ? halo_clamp01(wl_press.s.x) : 0, k = 1 - 0.04f * pr;
  const float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  HaloItem &p = wl_shape(HI_RRECT, cx, cy, r.w * k, r.h * k, r.h * k / 2, wl_mix(0, wl_mix(bg, 0xFFFFFF, 0.12f * pr), a));
  if (bg == 0) p.alpha = 0;  // (a quiet button: its words only)
  if (icon) {
    const float tw = halo_text_width(f, label) * k;
    HaloItem &ic = wl_text(gl_wl_ic26, WL_SEARCH, wl_mid_ic, 1, cx - tw / 2 - 6, cy, wl_mix(bg, ink, a), &p);
    ic.scale = k;
    HaloItem &t = wl_text(f, label, mid, 1, cx + 16, cy, wl_mix(bg, ink, a), &p);
    t.scale = k;
  } else {
    HaloItem &t = wl_text(f, label, mid, 1, cx, cy, bg ? wl_mix(bg, ink, a) : wl_mix(0, ink, a), bg ? &p : &halo_black);
    t.scale = k;
  }
}
static void wl_spinner(float x, float y, float r, uint32_t c) {
  HaloItem &it = wl_shape(HI_ARC, x, y, 3.5f, 0, r, c);
  it.a0 = wl_spin, it.a1 = wl_spin + 4.2f;
}

static void wlink_layout(const HaloView &view) {
  wl_n = 0;
  const int st = wl_state < 0 ? 0 : wl_state;
  const float in = halo_clamp01(wl_in.x);
  HaloView v = view;  // a state just shown: from 97 % and transparent
  v.a *= in, v.s *= 0.97f + 0.03f * in;
  wl_text(gl_title, TR(FL_WLINK, "Watch", "Часы"), wl_mid_title, 0, 32, 52, GL_TEXT, &halo_black);
  const bool near = wl_k.age_ms >= 0 && wl_k.age_ms < WL_AWAY_MS;
  const int left = rx_find_left_ms();
  if (st == 0) snprintf(wl_head, sizeof wl_head, "%s", TR(FL_WLINK, "Not connected", "Не подключены"));
  else if (st == 2) snprintf(wl_head, sizeof wl_head, "%s", near ? TR(FL_WLINK, "Connected", "Подключены") : TR(FL_WLINK, "Away", "Не рядом"));
  else if (left > 0) snprintf(wl_head, sizeof wl_head, "%s", TR(FL_WLINK, "Searching\xE2\x80\xA6", "Поиск\xE2\x80\xA6"));
  else if (lang_ru(FL_WLINK)) snprintf(wl_head, sizeof wl_head, "Найдено: %d", wl_ln);
  else snprintf(wl_head, sizeof wl_head, wl_ln == 1 ? "1 found" : "%d found", wl_ln);
  wl_text(gl_t20, wl_head, wl_mid_20, 2, 448, 54, st == 2 && near ? WL_GREEN : GL_DIM, &halo_black);

  if (st == 0) {  // nothing kept: a dim watch, the words, Find watch
    wl_watch(CX, 190, 2.4f, WL_FAINT, 0x121316, false, 1);
    wl_text(gl_t24, TR(FL_WLINK, "No watch yet", "Часов нет"), wl_mid_24, 1, CX, 286, GL_TEXT, &halo_black);
    wl_text(gl_wl_t17, TR(FL_WLINK, "Turn Presence on in the watch project", "Нужен Presence в проекте часов"), wl_mid_17, 1, CX, 318, GL_DIM, &halo_black);
    wl_button(WB_FIND, TR(FL_WLINK, "Find watch", "Найти часы"), gl_wl_t28, wl_mid_28, WL_BLUE, WL_BLUE_INK, 1, true);
  } else if (st == 2) {  // kept: the card
    const RxWatch &w = wl_k;
    HaloItem &card = wl_rect(WL_X, 96, WL_W, 196, 30, WL_PILL);
    wl_watch(104, 170, 1.65f, GL_TEXT, WL_SCREEN, true, 1, WL_PILL);
    wl_shape(HI_CIRCLE, 132, 138, 0, 0, 13, WL_PILL);  // (the dot's rim)
    wl_shape(HI_CIRCLE, 132, 138, 0, 0, 9, near ? WL_GREEN : WL_FAINT);
    snprintf(wl_kname, sizeof wl_kname, "PopkaWatch");
    wl_text(gl_wl_t28, wl_kname, wl_mid_28, 0, 168, 146, GL_TEXT, &card);
    char ago[48];
    wl_ago(ago, sizeof ago, w.age_ms);
    snprintf(wl_kline, sizeof wl_kline, "\xC2\xB7\xC2\xB7%02X%02X  \xC2\xB7  %s", w.mac[1], w.mac[0], ago);
    wl_text(gl_wl_t22, wl_kline, wl_mid_22, 0, 168, 180, GL_DIM, &card);
    if (w.age_ms >= 0) {
      wl_battery(168, 220, w.pct, near ? WL_GREEN : GL_DIM, 1, 1, WL_PILL);
      if (w.pct >= 0) snprintf(wl_kpct, sizeof wl_kpct, "%d %%", w.pct);
      else snprintf(wl_kpct, sizeof wl_kpct, "--");
      wl_text(gl_wl_t22, wl_kpct, wl_mid_22, 0, 204, 220, GL_TEXT, &card);
      wl_bars(276, 230, w.rssi, GL_TEXT, 0.9f, 1, WL_PILL);
      snprintf(wl_kdbm, sizeof wl_kdbm, "%d dBm", w.rssi);
      wl_text(gl_wl_t17, wl_kdbm, wl_mid_17, 0, 310, 220, GL_DIM, &card);
    }
    wl_text(gl_wl_t17, wl_sure_ms ? TR(FL_WLINK, "Tap Forget again to unlink this watch", "\xC2\xABЗабыть\xC2\xBB ещё раз \xE2\x80\x94 отвязать часы")
                                  : TR(FL_WLINK, "Who is home and the vacuum come from this watch", "Кто дома и пылесос \xE2\x80\x94 от этих часов"),
            wl_mid_17, 1, CX, 330, wl_sure_ms ? WL_RED : GL_DIM, &halo_black);
    wl_button(WB_FORGET, TR(FL_WLINK, "Forget", "Забыть"), gl_t24, wl_mid_24, wl_sure_ms ? WL_RED : WL_PILL, wl_sure_ms ? 0x2B0B08 : WL_RED, 1);
    wl_button(WB_FIND2, TR(FL_WLINK, "Find again", "Искать снова"), gl_t24, wl_mid_24, WL_PILL, GL_TEXT, 1);
  } else {  // the search's list
    for (int i = 0; i < wl_ln; i++) {
      const RxWatch &w = wl_l[i];
      const float u = 1 - powf(1 - wl_row_in[i], 3), dx = (1 - u) * 60, y = WL_ROW_Y + i * WL_ROW_DY;
      HaloItem &pill = wl_rect(WL_X + dx, y, WL_W, WL_ROW_H, 26, wl_mix(0, WL_PILL, u));
      wl_watch(74 + dx, y + 40, 1.05f, GL_TEXT, WL_SCREEN, true, u, wl_mix(0, WL_PILL, u));
      wl_addr(wl_name[i], sizeof wl_name[i], w.mac);
      wl_text(gl_t20, wl_name[i], wl_mid_20, 0, 110 + dx, y + 28, wl_mix(0, GL_TEXT, u), &pill);  // (20: ends before Connect)
      wl_battery(110 + dx, y + 56, w.pct, GL_DIM, 0.8f, u, wl_mix(0, WL_PILL, u));
      if (w.pct >= 0) snprintf(wl_pct[i], sizeof wl_pct[i], "%d %%", w.pct);
      else snprintf(wl_pct[i], sizeof wl_pct[i], "--");
      wl_text(gl_wl_t17, wl_pct[i], wl_mid_17, 0, 138 + dx, y + 56, wl_mix(0, GL_DIM, u), &pill);
      wl_bars(196 + dx, y + 63, w.rssi, GL_DIM, 0.75f, u, wl_mix(0, WL_PILL, u));
      if (u > 0.98f) wl_button(WB_CONN0 + i, TR(FL_WLINK, "Connect", "Связать"), gl_t20, wl_mid_20, i == 0 ? WL_BLUE : WL_BTN, i == 0 ? WL_BLUE_INK : GL_TEXT, 1);
    }
    if (left > 0 && wl_ln < WL_ROWS) {  // still listening
      const float y = WL_ROW_Y + wl_ln * WL_ROW_DY;
      HaloItem &pill = wl_rect(WL_X, y, WL_W, WL_ROW_H, 26, 0x16171A);
      wl_spinner(72, y + 40, 13, GL_DIM);
      wl_text(gl_wl_t22, rx_air() ? TR(FL_WLINK, "Listening\xE2\x80\xA6", "Поиск\xE2\x80\xA6") : TR(FL_WLINK, "Waiting for Wi-Fi\xE2\x80\xA6", "Ожидание Wi-Fi\xE2\x80\xA6"), wl_mid_22, 0, 100, y + 40, GL_DIM, &pill);
    } else if (!wl_ln) {  // the search ended with nobody
      wl_text(gl_t24, TR(FL_WLINK, "No watch heard", "Часы не найдены"), wl_mid_24, 1, CX, 170, GL_TEXT, &halo_black);
      wl_text(gl_wl_t17, TR(FL_WLINK, "Presence on, the watch near the board?", "Presence включён, часы рядом?"), wl_mid_17, 1, CX, 204, GL_DIM, &halo_black);
    }
    wl_button(left > 0 ? WB_STOP : WB_AGAIN, left > 0 ? TR(FL_WLINK, "Stop", "Стоп") : TR(FL_WLINK, "Search again", "Искать снова"), gl_wl_t22, wl_mid_22, 0, GL_DIM, 1);
  }
  for (int i = wl_n; i < WL_IT; i++) {  // the rest: hidden, set afresh
    HaloItem &it = wl_it[i];
    it.kind = HI_CIRCLE, it.x = CX, it.y = CY, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  for (int i = 0; i < WL_IT; i++) halo_view_commit(wl_it[i], v);
}

static void wlink_draw() {
  for (int i = 0; i < wl_n; i++) halo_item_draw(wl_it[i]);
}
