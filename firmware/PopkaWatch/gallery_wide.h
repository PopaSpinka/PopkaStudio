// gallery_wide.h — the gallery of the rectangular watch, held wide (502 × 410) or tall (410 × 502), in one of its looks: Bento (9 of
// web/mockups/watch206-gallery.html) and the Drum with its kin (web/mockups/watch206-drum.html: 1 — the Drum, bigger;
// 8 — Letters, 9 — Clock; put in on 26 Nov 2026 for the user to try by hand, not tuned yet; Band (4) and the Grow
// transition removed on 1 Dec 2026 — commit 4840578 has them). Of the looks
// tried first (Carousel, Drum, Dock, Pages, Bento, Clock side, Rail, Accordion — commit dcd481d has them all) the user
// kept Bento and the Drum; the tiles (2C of watch206-wide.html) stay only for a gallery of games (its pills). A screen's
// look comes in its cards' p3 (studio.py GAL_LOOKS: 0 Bento, 1 Drum, 2 Letters, 3 Clock).
// Bento: tiles of two sizes in two columns, each into the shorter one — a tall one every fourth (and the live weather): a
// big number, a bar under a percent; a small one: its title and number. The page scrolls as one item of lib/Halo's list.
// Drum: rows through a window that stays — the row in it bigger, its number at the right; a spring in rows the finger
// drives up and down, stopping on a row. Letters: no window — the row in the middle big and white, a colored bar at its
// left. Clock: the time, the day and the battery at the top, a drum of three rows under them.
// A card's number — what its screen shows (gw_value: the battery, the brightness, the weather, Pomodoro's time), 4 times
// a second. A card opens its screen with Material's shared axis. Black, flat fills and alpha only: no gradients or shadows (the S3 draws those pixel by
// pixel). Held tall (HALO_WATCH, 1 Dec 2026: the user asked for the wide looks there too) the same looks by the narrower
// screen: Bento's columns 186 wide, a small tile's icon above its title (the number at the right); the Drum's number
// under its title (beside it it ran into a long title); the windows 382 wide, a little lower — under the status line.
// A screen's own look stays first there: the pills (p3 4). Included from gallery_rect.h (HALO_GAL_LOOKS), after rg_layer_build.

#ifdef HALO_WATCH  // held tall: 410 × 502
#define GW_WIN_W 382.0f      // the Drum's window (and a row's tap box)
#define GW_ROW_X 26.0f       // a row's circle: its left
#define GW_BAR_X 22.0f       // Letters: the bar, the title's left
#define GW_LET_X 44.0f
#define GW_COL_W 186.0f      // Bento: a column's width, the right one's left, the first tile's top
#define GW_COL_R 210.0f
#define GW_COL_L 14.0f
#define GW_BENTO_TOP 114.0f
#define GW_CLK_X 36.0f       // the Clock: the time's left, its middle; the day's and the battery's
#define GW_CLK_Y 96.0f
#define GW_DAY_Y 80.0f
#define GW_PCT_Y 110.0f
#define GW_CLK_UNDER 148.0f  // the Clock: no row above this
#else              // held wide: 502 × 410
#define GW_WIN_W WATCH_X(466.0f)
#define GW_ROW_X WATCH_X(40.0f)
#define GW_BAR_X WATCH_X(34.0f)
#define GW_LET_X WATCH_X(56.0f)
#define GW_COL_W WATCH_X(218.0f)
#define GW_COL_R WATCH_X(256.0f)
#define GW_COL_L WATCH_X(28.0f)
#define GW_BENTO_TOP WATCH_Y(72.0f)
#define GW_CLK_X WATCH_X(40.0f)
#define GW_CLK_Y WATCH_Y(70.0f)
#define GW_DAY_Y WATCH_Y(54.0f)
#define GW_PCT_Y WATCH_Y(84.0f)
#define GW_CLK_UNDER WATCH_Y(128.0f)
#endif

enum : uint8_t { RL_TILES, RL_BENTO, RL_DRUM, RL_LETTERS, RL_CLOCK };  // (RL_TILES: a gallery of games — gallery_rect.h's own code)
static inline bool gw_drum(int look) {  // the Drum and its kin: rows through a window that stays
  return look >= RL_DRUM;
}
#define GW_CH 5  // the look's own items: the window, the Clock's time, day, battery icon and percent
#define GW_DEEP 0x5E5F64
#define GW_GREEN 0x6DD58C
#define GW_TEXT 0xFFF8EE
#define GW_DIM 0x9A9A9F
#define GW_DATE 0xC9CACF
#define GW_BTN 0x3A3E44
#define GW_PILL 0x26292D
#define GW_INK 0x1B1B1F
#define GW_BENTO_R 22  // the tiles' corners: a corner's rows are drawn pixel by pixel — 22 px, not the mockup's 30
// The text is at its font's own size wherever a tile stands still (scale 1: a scaled glyph is sampled pixel by pixel —
// the lines at 0.73–0.92 cost 3 ms a core a frame)
extern const HaloFont gl_gw_t17, gl_gw_n22, gl_gw_n60, gl_gw_t46, gl_gw_t52, gl_gw_n40, gl_gw_ic38;  // (studio.py: WATCH_WIDE_FONTS)
extern const HaloFont gl_w_n30, gl_w_ic30;                                                       // (studio.py: WATCH_FONTS)
extern const HaloFont gl_t20;                                                                    // (studio.py: GALLERY_FONTS)

static void gw_value(const FaceLayer &L, bool live, char *out, int n, int depth = 0);  // (gallery_value.h: after every screen's code)

// Items in PSRAM (zeroed, then made: their own defaults)
static HaloItem *gw_items(int n) {
  void *p = nullptr;
#ifndef __EMSCRIPTEN__
  p = heap_caps_calloc(n, sizeof(HaloItem), MALLOC_CAP_SPIRAM);
#endif
  if (!p) p = calloc(n, sizeof(HaloItem));
  HaloItem *it = (HaloItem *)p;
  for (int k = 0; k < n; k++) new (it + k) HaloItem();
  return it;
}

static HaloSpringK K_GW_SNAP;
static int gw_owner;  // the finger's owner while it drives the Drum
// glook N: every gallery's cards' p3 = N (the look), as if the studio had sent it; gopen C: the gallery's card
// C opens, as a tap on it would. Taken in the frame task (gal_update), where the cards are read
static volatile int gw_cmd_look = -1, gw_cmd_open = -1;
static void gw_commands() {
  static bool done;
  if (done) return;
  done = true;
  halo_command("glook", [](const char *a) { gw_cmd_look = constrain(atoi(a), 0, 15); });
  halo_command("gopen", [](const char *a) { gw_cmd_open = max(0, atoi(a)); });
}
static float gw_m_title, gw_m_t24, gw_m_t17, gw_m_n22, gw_m_n30, gw_m_n60, gw_m_ic30;
static float gw_m_t20, gw_m_t46, gw_m_t52, gw_m_n40, gw_m_ic38;
static void gw_init() {
  static bool ready;
  if (ready) return;
  ready = true;
  K_GW_SNAP = halo_spring(0.40f, 0.86f);  // (the mockup's: stiffness 210, a light bounce)
  gw_m_title = halo_text_mid(gl_title, "Hx"), gw_m_n30 = halo_text_mid(gl_w_n30, "0");
  gw_m_t24 = halo_text_mid(gl_t24, "Hx"), gw_m_t17 = halo_text_mid(gl_gw_t17, "Hx");
  gw_m_n22 = halo_text_mid(gl_gw_n22, "0"), gw_m_n60 = halo_text_mid(gl_gw_n60, "0");
  gw_m_ic30 = halo_text_mid(gl_w_ic30, "");
  gw_m_t20 = halo_text_mid(gl_t20, "Hx"), gw_m_t46 = halo_text_mid(gl_gw_t46, "Hx"), gw_m_t52 = halo_text_mid(gl_gw_t52, "Hx");
  gw_m_n40 = halo_text_mid(gl_gw_n40, "0"), gw_m_ic38 = halo_text_mid(gl_gw_ic38, "");
}

// The Drum and its kin, each: the window's middle, a row (px, and 1 / it), how much closer the rows are further out, the
// window's height and corners (web/mockups/watch206-drum.html 1, 8, 9)
struct GwDrum {
  float cy, px, inv, q, wh, wr, top;  // (top: a row fades out above it — under the time at the top)
};
static const GwDrum &gw_dk(int look) {
#ifdef HALO_WATCH  // held tall: lower — under the status line, the middle of what's left
  static const GwDrum K[3] = {{270, 120, 1 / 120.0f, 10, 120, 60, 80},   // Drum
                              {262, 112, 1 / 112.0f, 8, 100, 30, 70},    // Letters (no window: a tap's box)
                              {320, 108, 1 / 108.0f, 8, 108, 54, 0}};   // Clock
#else
  static const GwDrum K[3] = {{222, 120, 1 / 120.0f, 10, 120, 60, 60},   // Drum
                              {216, 112, 1 / 112.0f, 8, 100, 30, 50},    // Letters (no window: a tap's box)
                              {276, 108, 1 / 108.0f, 8, 108, 54, 0}};   // Clock
#endif
  return K[constrain(look - RL_DRUM, 0, 2)];
}
// Near the time at the top (below top) and the glass's bottom edge a row fades out
static inline float gw_edge(float y, float top) {
  return halo_clamp01((y - top) * (1 / 38.0f)) * halo_clamp01((HALO_H - 6 - y) * (1 / 34.0f));
}

static uint32_t gw_mix(uint32_t a, uint32_t b, float t) {  // a toward b by t
  const int k = (int)(halo_clamp01(t) * 256 + 0.5f);
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    const int ca = (a >> s) & 255, cb = (b >> s) & 255;
    out |= (uint32_t)(ca + (((cb - ca) * k) >> 8)) << s;
  }
  return out;
}
static inline uint32_t gw_tint(uint32_t c, float k) {  // the color k of the way from black: a tile's dark fill
  return gw_mix(0, c, k);
}
static inline int gw_round(float x) {
  return (int)(x >= 0 ? x + 0.5f : x - 0.5f);
}
static inline float gw_abs(float x) {
  return x < 0 ? -x : x;
}
// The Clock's words from the face's (fc_time "10:09", fc_date "THU, NOV 26" or «ПН, 14 ДЕК»): the time, "THU 26" /
// «ПН 14» — the weekday (up to its comma, whole letters: UTF-8) and the day's number (the date's first word of digits) —,
// the battery's percent
static void gw_clock(GalRun &g) {
  snprintf(g.tm, sizeof(g.tm), "%s", fc_time);
  const char *cm = strchr(fc_date, ','), *num = nullptr;
  for (const char *p = cm; p && *p && !num; p++)
    if (*p >= '0' && *p <= '9' && p[-1] == ' ') num = p;
  if (fc_date[0] && cm && num) {
    int nd = 0;
    while (num[nd] >= '0' && num[nd] <= '9') nd++;
    snprintf(g.day, sizeof(g.day), "%.*s %.*s", (int)(cm - fc_date), fc_date, nd, num);
  } else g.day[0] = 0;
  const HaloBattery b = halo_battery();
  if (b.ok && b.present && b.percent >= 0) snprintf(g.pct, sizeof(g.pct), "%d%%", b.percent);
  else g.pct[0] = 0;
}

static void gw_text(HaloItem &it, const HaloFont &f, const char *s, float mid, int align, float x, float y, float sc,
                    uint32_t color, float alpha, const HaloItem *on) {
  it.kind = HI_TEXT, it.font = &f, it.text = s, it.align = align, it.color = color, it.on = on, it.on_black = false;
  it.x = x, it.y = y + (f.line / 2.0f - mid) * sc, it.scale = sc, it.alpha = alpha, it.spacing = 0;
}
static void gw_rrect(HaloItem &it, float cx, float cy, float w, float h, float r, float sc, uint32_t color, float alpha,
                     bool on_black = true) {
  it.kind = HI_RRECT, it.x = cx, it.y = cy, it.w = w, it.h = h, it.r = r, it.scale = sc, it.color = color;
  it.alpha = alpha, it.on_black = on_black, it.on = nullptr;
}
static void gw_circle(HaloItem &it, float cx, float cy, float r, float sc, uint32_t color, float alpha, bool on_black = true) {
  it.kind = HI_CIRCLE, it.x = cx, it.y = cy, it.r = r, it.scale = sc, it.color = color, it.alpha = alpha;
  it.on_black = on_black, it.on = nullptr;
}

#if HAS_FACEPICK
extern const HaloFont gl_fp_n22;
static const char *fp_card_sub(const FaceLayer &L);  // (facepick.h: Watch faces' card — the name of the face that is on)
static bool fp_opens(const FaceLayer &L);            // (… is it that card)
#endif
// Where each tile stands (gal_rebuild): two columns, a tall tile every fourth (and the live weather) — each into the
// shorter column; the page's height
static float gw_place(const FaceScreen &S, RgCell *cell, int n) {
  float hl = 0, hr = 0;
  for (int c = 0; c < n; c++) {
#if HAS_FACEPICK  // (Watch faces: a name under its title, no number for a tall tile — always a small one)
    const bool big = (c % 4 == 0 && !fp_opens(S.layers[cell[c].layer])) || (c == 0 && rg_live(S.layers[cell[c].layer]));
#else
    const bool big = c % 4 == 0 || (c == 0 && rg_live(S.layers[cell[c].layer]));
#endif
    const float h = big ? 210 : 100;
    const bool right = hr < hl;
    cell[c].x = right ? GW_COL_R : GW_COL_L, cell[c].y = GW_BENTO_TOP + (right ? hr : hl), cell[c].w = GW_COL_W, cell[c].h = h;
    (right ? hr : hl) += h + 10;
  }
  return GW_BENTO_TOP + fmaxf(hl, hr) - 10 + 22;
}

// Opened (or made): from the top — the Drum on its second row (one above, the rest below); the Clock's own time — the
// one along the top edge away
static void gw_enter(GalRun &g) {
  if (!g.look) return;
  gw_init();
  if (!g.ch) g.ch = gw_items(GW_CH);
  g.lo = 0, g.hi = max(0, g.cells - 1);
  halo_spring_set(g.snap, gw_drum(g.look) && g.cells > 2 ? 1 : 0);
  g.tt_k = g.look == RL_CLOCK ? 0 : 1;
  g.held = false, g.armed = -1, g.val_ms = 0;
  for (auto &h : g.hit) h[2] = 0;
}
static int gw_focus(const GalRun &g) {
  return constrain(gw_round(g.snap.x), g.lo, g.hi);
}

// The Drum's finger: up and down, the rows with it (a row's px: gw_dk); past the ends — rubber. Let go: a fling's 0.2 s on (up
// to 3 rows away), the nearest row, the spring there (no halo_heavy at its start: these frames are light enough ahead
// of the scan — with the hint the frames switched ahead ↔ behind mid-motion, a frame shown twice)
static void gw_snap(GalRun &g, float dt) {
  HaloFinger &f = halo_finger;
  const GwDrum &K = gw_dk(g.look);
  const float px = K.px, inv = K.inv;
  if (f.drag_start && !f.horiz && !g.held && halo_finger_claim(&gw_owner)) g.held = true, g.g0 = g.snap.x, g.f0 = f.y;
  if (g.held && f.down && f.owner == &gw_owner) {
    float p = g.g0 - (f.y - g.f0) * inv;
    if (p < g.lo) p = g.lo - halo_rubber((g.lo - p) * px) * inv;
    if (p > g.hi) p = g.hi + halo_rubber((p - g.hi) * px) * inv;
    g.snap.x = p, g.snap.v = -f.vy * inv;
    return;
  }
  if (g.held) {  // let go
    g.held = false;
    const int from = gw_round(g.g0), t = constrain(gw_round(g.snap.x + g.snap.v * 0.2f), from - 3, from + 3);
    g.snap.target = (float)constrain(t, g.lo, g.hi);
  }
  if (g.snap.x == g.snap.target && g.snap.v == 0) return;
  halo_spring_run(g.snap, K_GW_SNAP, dt);
  if (gw_abs(g.snap.x - g.snap.target) < 0.0015f && gw_abs(g.snap.v) < 0.02f) g.snap.x = g.snap.target, g.snap.v = 0;
}
// The Drum's window the rows go through, the Clock's words (the gallery's own items: drawn before its first card)
static void gw_chrome_draw(const GalRun &g) {
  if (!gw_drum(g.look) || !g.ch) return;
  for (int k = 0; k < GW_CH; k++)
    if (g.ch[k].alpha > 0.004f) halo_item_draw(g.ch[k]);
}

static int gw_hit(const GalRun &g, float x, float y) {
  for (int c = g.cells - 1; c >= 0; c--) {
    const float *r = g.hit[c];
    if (r[2] > 0 && x >= r[0] && x <= r[0] + r[2] && y >= r[1] && y <= r[1] + r[3]) return c;
  }
  return -1;
}

// The tiles' numbers (and the live tile's line), 4 times a second: from gw_update on the board, from the layout too —
// the studio's page lays a screen out without updating it
static void gw_refresh(const FaceScreen &S, GalRun &g) {
  if (g.val_ms && halo_ms() - g.val_ms < 250) return;
  g.val_ms = halo_ms() | 1;
  for (int c = 0; c < g.cells; c++) {
    const FaceLayer &L = S.layers[g.cell[c].layer];
    const bool live = c == 0 && rg_live(L);
    gw_value(L, live, g.val[c], sizeof(g.val[c]));
    FaceRun &R = S.run[g.cell[c].layer];
    if (live && R.txt) {
      snprintf(R.txt, RG_TXT_N, "%s, %s", wx_city[0].name, wx_word(FL_CARD, wx_day(0).kind & 3, WXW_LOWER));
    }
  }
  if (g.look == RL_CLOCK) gw_clock(g);
}

// A tile opens its screen (the frame after: face.h gallery_tick)
static void gw_request(const FaceScreen &S, const GalRun &g, int c, int depth) {
  gl_req = &S.layers[g.cell[c].layer], gl_req_depth = depth;
}

// Still and on top: the finger, the tiles' numbers, a tap
static void gw_update(FaceScreen &S, float dt, int depth) {
  GalRun &g = *S.gal;
  HaloFinger &f = halo_finger;
  HaloList &page = g.list;
  const bool drum = gw_drum(g.look);
  // (a touch on a page or a drum still flying only stops it: gal_flying; the drum — by its rows, 1 a second)
  const bool caught = f.pressed && (drum ? gw_abs(g.snap.v) > 1 : gal_flying(page));
  if (drum) gw_snap(g, dt);
  else halo_list_update(page, dt);
  gw_refresh(S, g);
  if (f.pressed) g.armed = caught ? -1 : gw_hit(g, f.x0, f.y0), g.press_ms = halo_ms();
  if (f.dragging) g.armed = -1;
  if (f.tap && g.armed >= 0 && depth >= 0) {  // (the Drum: a row not in the window comes into it first)
    if (!drum || g.armed == gw_focus(g)) gw_request(S, g, g.armed, depth);
    else g.snap.target = (float)constrain(g.armed, g.lo, g.hi);
  }
  // A press shows 90 ms after the touch (or with the tap): a finger that goes on to scroll moves first — so no frame
  // of a press just before the scroll's first one (it switched the frames ahead → behind the scan mid-motion: one
  // shown twice on every scroll that started on a tile, 26 Nov 2026)
  const bool shown = (f.down && halo_ms() - g.press_ms >= 90) || f.tap;
  for (int c = 0; c < g.cells; c++) press_update(g.press[c], c == g.armed && shown, dt);
  if (!f.down) g.armed = -1;
  // The time at the top goes away with the first 36 dp of scrolling, as the watch's (the Drum doesn't scroll: it stays;
  // the Clock has its own)
  if (drum) return void(g.tt_k = g.look == RL_CLOCK ? 0 : 1);
  g.tt_k = 1 - halo_clamp01((page.top - page.scroll) / (36 * DP));
  g.sc_pos.target = halo_list_progress(page);
  halo_spring_run(g.sc_pos, K_M3_DEFAULT, dt);
  if (page.moving || f.owner == &page) g.sc_idle_ms = halo_ms();
  g.sc_vis.target = halo_ms() - g.sc_idle_ms < 2000;
  halo_spring_run(g.sc_vis, K_SC_VIS, dt);
}

// A row of the Drum and its kin, d rows from the window (fractional while it turns): web/mockups/watch206-drum.html's
// numbers. What a row's text lies on: the window (in it, still), black (clear of it), or both (crossing its edge — blended)
static void gw_row(GalRun &g, int c, HaloItem *it, const char *icon, const char *title, const char *sub, const char *val,
                   uint32_t acc, float k, float a) {
  const GwDrum &K = gw_dk(g.look);
  const float d = c - g.snap.x, ad = gw_abs(d);
  if (ad > 2.3f) return;
  const bool hv = val[0] != 0, hs = sub && sub[0];
  const float ry = K.cy + (d < 0 ? -1 : 1) * (K.px * ad - K.q * ad * ad), f = halo_clamp01(1 - ad);
  const float va = halo_clamp01(1 - 2.4f * ad) * a, off = gw_abs(ry - K.cy);
  const HaloItem *win = &g.ch[0];
  float shown = 0;  // the title's alpha: a row that can't be seen can't be tapped
  switch (g.look) {
    case RL_DRUM:
    case RL_CLOCK: {  // the circle with the icon, the title, the number at the right
      const bool clock = g.look == RL_CLOCK;
      const float rk = (1 - (clock ? 0.26f : 0.24f) * fminf(ad, 1.6f)) * k;
      float ac = halo_clamp01(1 - (clock ? 0.42f : 0.45f) * ad) * a * gw_edge(ry, K.top);
      if (clock) ac *= halo_clamp01((ry - GW_CLK_UNDER) * (1 / 40.0f));  // (under the time: none)
      const bool black = off > K.wh * 0.5f + 22;
      const HaloItem *on = ad < 0.02f ? win : black ? &halo_black : nullptr;
      const float r = clock ? 30 : 34, tx = clock ? 76 : 84;
      gw_circle(it[1], GW_ROW_X + r * rk, ry, r, rk, acc, ac, black || ac > 0.999f);
      gw_text(it[2], clock ? gl_w_ic30 : gl_gw_ic38, icon, clock ? gw_m_ic30 : gw_m_ic38, 1, it[1].x, ry, rk, GW_INK, ac, &it[1]);
#ifdef HALO_WATCH  // held tall: the number under the title (in the window; the title goes up a little for it)
      const float up = hv ? 16 * f : 0;
      gw_text(it[3], gl_gw_t46, title, gw_m_t46, 0, GW_ROW_X + tx * rk, ry - up, rk, gw_mix(GW_TEXT, GW_DIM, halo_clamp01(ad)), ac, on);
      if (hv) gw_text(it[4], gl_w_n30, val, gw_m_n30, 0, GW_ROW_X + tx * rk, ry + 26 * f, 1, acc, va, on);
#else
      gw_text(it[3], gl_gw_t46, title, gw_m_t46, 0, GW_ROW_X + tx * rk, ry, rk, gw_mix(GW_TEXT, GW_DIM, halo_clamp01(ad)), ac, on);
      if (hv) gw_text(it[4], gl_gw_n40, val, gw_m_n40, 2, HALO_W - 46, ry, 1, acc, va, on);
#endif
      shown = ac;
      break;
    }
    case RL_LETTERS: {  // a bar in the screen's color at the left, the title big, the line under it, the number at the right
      const float rk = (1 - 0.3f * fminf(ad, 1.6f)) * k, ac = halo_clamp01(1 - 0.36f * ad) * a * gw_edge(ry, K.top);
      gw_rrect(it[0], GW_BAR_X, ry, 8, 72, 4, 1, acc, f * ac);
      gw_text(it[3], gl_gw_t52, title, gw_m_t52, 0, GW_LET_X, ry - 14 * f, rk, gw_mix(GW_TEXT, GW_DEEP, halo_clamp01(ad)), ac, &halo_black);
      if (hs) gw_text(it[5], gl_t20, sub, gw_m_t20, 0, GW_LET_X + 2, ry + 28, 1, GW_DIM, f * f * ac, &halo_black);
      if (hv) gw_text(it[4], gl_gw_n40, val, gw_m_n40, 2, HALO_W - 44, ry - 14 * f, 1, acc, va, &halo_black);
      shown = ac;
      break;
    }
  }
  if (shown < 0.05f) return;
  float *hit = g.hit[c];
  if (ad < 0.5f) {  // in the window: the window (Letters: its row's box)
    hit[0] = (HALO_W - GW_WIN_W) * 0.5f, hit[1] = K.cy - K.wh * 0.5f, hit[2] = GW_WIN_W, hit[3] = K.wh;
  } else {
    hit[0] = (HALO_W - GW_WIN_W) * 0.5f, hit[1] = ry - 46, hit[2] = GW_WIN_W, hit[3] = 92;
  }
}

// A title a little narrower when it would run into the tile's edge or its icon (a long Russian word: «Настройки»,
// «Диктофон»): only such a one is scaled — the others stay at their font's size (see above: a scaled line costs)
static float gw_fit(const char *s, float room) {
  const float tw = (float)halo_text_width(gl_t24, s);
  return tw > room ? fmaxf(0.8f, room / tw) : 1;
}
// A tile: a tall one — the title, the icon at the right, a big number (a bar under a percent), the line; a small one —
// the icon, the title and the number under it (no number — the title alone: a card's line is too long here)
static void gw_card(const FaceScreen &S, int i, GalRun &g, int c, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  HaloItem *it = R.g;
  const bool live = c == 0 && rg_live(L);
  const char *icon = live ? RG_WX_GLYPH[wx_day(0).kind & 3] : gl_str(L.icon);
#if HAS_FACEPICK
  const char *title = gl_str(L.text), *sub = fp_card_sub(L) ? fp_card_sub(L) : gl_str(L.sub), *val = g.val[c];
#else
  const char *title = gl_str(L.text), *sub = gl_str(L.sub), *val = g.val[c];
#endif
  const bool hv = val[0] != 0;
  const uint32_t acc = L.color;
  const float k = 1 - 0.05f * halo_clamp01(g.press[c].s.x);  // a press: the tile a little smaller
  float *hit = g.hit[c];
  hit[2] = 0;
  for (int j = 0; j < RG_CARD_ITEMS; j++) it[j].alpha = 0;
  const RgCell &q = g.cell[c];
  const float y = q.y + g.list.scroll, w = q.w, h = q.h;
  if (gw_drum(g.look)) {
    gw_row(g, c, it, icon, title, sub, val, acc, k, a);
  } else if (y <= HALO_H && y + h >= 0) {
    const float cx = q.x + w * 0.5f, cy = y + h * 0.5f, hw = w * 0.5f, hh = h * 0.5f;
    if (h < 150) {
#if HAS_FACEPICK
      const char *const on = fp_card_sub(L);
      const bool hv = on || val[0];
#endif
      gw_rrect(it[0], cx, cy, w, h, GW_BENTO_R, k, L.color2, a);
#ifdef HALO_WATCH  // held tall (a column 186 wide): the icon at the top left, the number at the top right, the title under them
      gw_circle(it[1], cx + (40 - hw) * k, cy + (36 - hh) * k, 24, k, acc, a);
      gw_text(it[2], gl_w_ic30, icon, gw_m_ic30, 1, it[1].x, it[1].y, k, GW_INK, a, &it[1]);
      if (hv) gw_text(it[4], gl_gw_n22, val, gw_m_n22, 2, cx + (hw - 18) * k, cy + (36 - hh) * k, k, acc, a, &it[0]);
      gw_text(it[3], gl_t24, title, gw_m_t24, 0, cx + (18 - hw) * k, cy + (78 - hh) * k, k, GW_TEXT, a, &it[0]);
#else
      gw_circle(it[1], cx + (46 - hw) * k, cy, 26, k, acc, a);
      gw_text(it[2], gl_w_ic30, icon, gw_m_ic30, 1, it[1].x, cy, k, GW_INK, a, &it[1]);
      gw_text(it[3], gl_t24, title, gw_m_t24, 0, cx + (84 - hw) * k, cy - (hv ? 14 : 0) * k, k * gw_fit(title, w - 96), GW_TEXT, a, &it[0]);
      if (hv) gw_text(it[4], gl_gw_n22, val, gw_m_n22, 0, cx + (84 - hw) * k, cy + 16 * k, k, acc, a, &it[0]);
#if HAS_FACEPICK
      if (on) {  // (a name, not a number: letters, as wide as it can be)
        const float tw = (float)halo_text_width(gl_fp_n22, on);
        it[4].font = &gl_fp_n22, it[4].text = on, it[4].scale = tw > w - 96 ? k * fmaxf(0.7f, (w - 96) / tw) : k;
        it[4].y = cy + 16 * k + (gl_fp_n22.line / 2.0f - gw_m_n22) * it[4].scale;
      }
#endif
#endif
    } else {
#ifdef HALO_WATCH  // held tall (a column 186 wide): the icon above the title — beside it a long one ran into it
      const float lx = 18, ty = 80, ny = 130, sy = 172, by0 = 194;
      gw_circle(it[1], cx + (40 - hw) * k, cy + (38 - hh) * k, 24, k, acc, a);
      gw_text(it[3], gl_t24, live ? wx_city[0].name : title, gw_m_t24, 0, cx + (lx - hw) * k, cy + (ty - hh) * k, k, GW_DATE, a, &it[0]);
#else
      const float lx = 22, ny = 110, sy = 164, by0 = 189;
      gw_circle(it[1], cx + (hw - 42) * k, cy + (38 - hh) * k, 24, k, acc, a);
      gw_text(it[3], gl_t24, live ? wx_city[0].name : title, gw_m_t24, 0, cx + (22 - hw) * k, cy + (36 - hh) * k,
              k * gw_fit(live ? wx_city[0].name : title, w - 96), GW_DATE, a, &it[0]);
#endif
      gw_rrect(it[0], cx, cy, w, h, GW_BENTO_R, k, gw_tint(acc, 0.2f), a);
      gw_text(it[2], gl_w_ic30, icon, gw_m_ic30, 1, it[1].x, it[1].y, k, GW_INK, a, &it[1]);
      if (hv) gw_text(it[4], gl_gw_n60, val, gw_m_n60, 0, cx + (lx - hw) * k, cy + (ny - hh) * k, k, acc, a, &it[0]);
      gw_text(it[5], gl_gw_t17, live ? wx_word(FL_CARD, wx_day(0).kind & 3) : sub, gw_m_t17, 0, cx + (lx - hw) * k, cy + (sy - hh) * k,
              k, GW_DIM, a, &it[0]);
      const size_t n = strlen(val);
      if (n > 1 && val[n - 1] == '%') {  // a percent: a bar under it
        const float bw = w - 2 * lx, fill = bw * halo_clamp01(atoi(val) * 0.01f), by = cy + (by0 - hh) * k;
        gw_rrect(it[6], cx, by, bw, 10, 5, k, GW_BTN, a, false);
        if (fill > 10) gw_rrect(it[7], cx + (lx + fill * 0.5f - hw) * k, by, fill, 10, 5, k, acc, a, false);
      }
    }
    hit[0] = q.x, hit[1] = y, hit[2] = w, hit[3] = h;
  }
  for (int j = 0; j < RG_CARD_ITEMS; j++) halo_view_commit(it[j], v);
  // The live tile's temperature roll (the tiles' own: rg_layer_build) — hidden here (Bento writes the number as text);
  // left as the tiles laid it out, it stayed on screen over every screen opened from the gallery
  if (R.txt) halo_roll_layout(R.roll, 0, 0, GW_TEXT, 0, &halo_black, v);
  R.ax = it[0].alpha > 0 ? it[0].x : it[1].x, R.ay = it[0].alpha > 0 ? it[0].y : it[1].y;
}

// The look's own items: the Drum's and the Clock's window, the Clock's time, day and battery
static void gw_chrome(const FaceScreen &S, GalRun &g, float a, const HaloView &v) {
  HaloItem *ch = g.ch;
  for (int k = 0; k < GW_CH; k++) ch[k].alpha = 0;
  if (gw_drum(g.look)) {
    const GwDrum &K = gw_dk(g.look);
    if (g.look != RL_LETTERS) gw_rrect(ch[0], HALO_W * 0.5f, K.cy, GW_WIN_W, K.wh, K.wr, 1, GW_PILL, a);
    if (g.look == RL_CLOCK) {
      gw_text(ch[1], gl_gw_n60, g.tm, gw_m_n60, 0, GW_CLK_X, GW_CLK_Y, 1, GW_TEXT, a, &halo_black);
      gw_text(ch[2], gl_t20, g.day, gw_m_t20, 2, HALO_W - GW_CLK_X, GW_DAY_Y, 1, GW_DATE, a, &halo_black);
      ch[2].spacing = 1;
      const float pa = g.pct[0] ? a : 0, pw = (float)halo_text_width(gl_gw_n22, g.pct);
      gw_text(ch[3], gl_w_ic30, "\xEF\x89\x80", gw_m_ic30, 1, HALO_W - GW_CLK_X - pw - 22, GW_PCT_Y, 0.8f, GW_GREEN, pa, &halo_black);
      gw_text(ch[4], gl_gw_n22, g.pct, gw_m_n22, 2, HALO_W - GW_CLK_X, GW_PCT_Y, 1, GW_GREEN, pa, &halo_black);
    }
  }
  for (int k = 0; k < GW_CH; k++) halo_view_commit(ch[k], v);
}

// A part of the gallery, through the view v (a = 0 — hidden)
static void gw_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  HaloItem *it = R.g;
  GalRun &g = *S.gal;
  if (!g.ch) gw_enter(g);
  int c = -1;
  for (int k = 0; k < g.cells; k++)
    if (g.cell[k].layer == i) c = k;
  if ((L.kind == FL_CARD && c < 0) || L.kind == FL_EDGE) {
    for (int j = 0; j < RG_CARD_ITEMS; j++) it[j].alpha = 0, halo_view_commit(it[j], v);
    return;
  }
  switch (L.kind) {
    case FL_TITLE: {  // over the page: it scrolls with it (none on the Drum and its kin)
      const float y = g.list.scroll + RG_TITLE_Y;
      gw_text(it[0], RG_FONT_TITLE, gl_str(L.text), R.mid, 0, RG_TITLE_X, y, 1, L.color, gw_drum(g.look) ? 0 : a, &halo_black);
      it[0].on_black = true;
      halo_view_commit(it[0], v);
      R.ax = RG_TITLE_X, R.ay = y;
      break;
    }
    case FL_CARD:
      if (c == 0) {
        gw_refresh(S, g);
        if (g.ch) gw_chrome(S, g, a, v);
      }
      gw_card(S, i, g, c, a, v);
      break;
    case FL_SCROLL: {  // at the right edge while the page moves; nothing to scroll — none
      const float track = HALO_H - RG_SC_TOP - RG_SC_END, size = track * constrain(halo_list_visible(g.list), 0.2f, 1.0f);
      const float y0 = RG_SC_TOP + (track - size) * halo_clamp01(g.sc_pos.x), x = RG_SC_X;
      const float al = !gw_drum(g.look) && g.list.total > HALO_H && g.sc_vis.x > 0.01f ? g.sc_vis.x * a : 0;
      for (int j = 0; j < 2; j++) {
        HaloItem &s = it[j];
        s.kind = HI_RRECT, s.x = x, s.y = j ? y0 + size / 2 : RG_SC_TOP + track / 2, s.w = RK(6), s.h = j ? size : track, s.r = RK(3);
        s.scale = 1, s.color = j ? L.color : L.color2, s.alpha = al, s.on_black = !j;
        halo_view_commit(s, v);
      }
      it[2].alpha = 0, halo_view_commit(it[2], v);
      R.ax = x, R.ay = RG_SC_TOP + track / 2;
      break;
    }
  }
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  for (int j = 0; j < RG_CARD_ITEMS; j++) box_add(R.box, it[j]);
}
