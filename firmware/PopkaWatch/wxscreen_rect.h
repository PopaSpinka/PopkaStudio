// wxscreen_rect.h — the Weather screen on a rectangular screen (variant W4 of web/mockups/rect-screens.html). The layers
// are the round watch's (wxscreen.h), with the same pager and the same numbers; only their places and two of their
// looks are this board's: the top clock is a straight line in the corner, the high/low layer also says the sky in words,
// the hourly layer is a smooth line of the temperature for the next eight hours with captions under it, the page dots
// stand in a row. A chart is a mask baked when its numbers change (a new hour, new weather), one page per tick.
// Included from wxscreen.h in place of its layout when HALO_ROUND is not defined.

#if defined(HALO_WATCH)  // a rectangular watch, 410 × 502 (direction B of web/mockups/watch206-look.html): the city and
// the sky in words along the top, the time over them in the middle; the sky and the temperature big; the high/low at
// the left and "feels like" at the right under them; then a pill of four hours — now and the next three: the degrees,
// the sky, the hour (as the round watch's pill, with the degrees); the page dots at the bottom
#define RW_CITY_X WATCH_SX(26.0f)       // (the heights: WATCH_Y — the 2.06's, in proportion on a shorter watch;
                                   // a small watch's widths too: WATCH_SX)
#define RW_CITY_Y WATCH_Y(84.0f)
#define RW_ICON_X WATCH_SX(76.0f)
#define RW_ICON_Y WATCH_Y(184.0f)
#define RW_TEMP_X WATCH_SX(136.0f)
#define RW_TEMP_Y WATCH_Y(182.0f)
#define RW_TEXT_R (W - WATCH_SX(26.0f))
#define RW_WORD_Y WATCH_Y(84.0f)
#define RW_HILO_X WATCH_SX(26.0f)        // the high/low: its left end
#define RW_HILO_A 0
#define RW_HILO_Y WATCH_Y(270.0f)
#define RW_FEELS_Y WATCH_Y(270.0f)
#define RW_TIME_R CX
#define RW_TIME_A 1
#define RW_TIME_Y WATCH_SY(30.0f)
#define RW_PILL_X WATCH_SX(14.0f)        // the hours' pill
#define RW_PILL_Y WATCH_Y(300.0f)
#define RW_PILL_W (HALO_W - WATCH_SX(28.0f))
#define RW_PILL_H WATCH_Y(142.0f)
#define RW_COLS 4
#define RW_COL_X0 (RW_PILL_X + WATCH_SX(50.0f))
#define RW_COL_STEP ((RW_PILL_W - WATCH_SX(100.0f)) / (RW_COLS - 1))
#define RW_HDEG_Y (RW_PILL_Y + WATCH_Y(34.0f))
#define RW_HICON_Y (RW_PILL_Y + WATCH_Y(74.0f))
#define RW_HTIME_Y (RW_PILL_Y + WATCH_Y(114.0f))
#define RW_DOTS_Y WATCH_Y(474.0f)
#define RW_DOT_R WATCH_SX(4.0f)
#define RW_DOT_STEP WATCH_SX(14.0f)
#define RW_CHART_X 12  // (no chart here: the hourly layer is the pill)
#define RW_CHART_Y 300
#define RW_CHART_W 8
#define RW_CHART_H 8
#define RW_LINE_X0 0.0f
#define RW_LINE_X1 7.0f
#define RW_LINE_TOP 0.0f
#define RW_LINE_BOTTOM 7.0f
#define RW_LINE_HALF 1.5f
#define RW_MIN_RANGE 6.0f
#define RW_LABEL_X 0.0f
#define RW_LABEL_STEP 0.0f
#define RW_LABEL_Y 0.0f
#define RW_PILL_R WATCH_SY(46.0f)
extern const HaloFont gl_w_n26;  // (studio.py: WATCH_FONTS)
#elif defined(HALO_WATCH_WIDE)  // the watch held wide, 502 × 410 (3A of web/mockups/watch206-wide.html): today at the left
// — the city, the sky and the temperature big, the sky in words, the high/low, feels like; at the right the watch's pill
// of four hours, in rows here: the hour, the sky, the degrees; the time in the corner, the page dots under today
#define RW_CITY_X 36.0f
#define RW_CITY_Y 46.0f
#define RW_ICON_X 84.0f
#define RW_ICON_Y 152.0f
#define RW_TEMP_X 140.0f
#define RW_TEMP_Y 152.0f
#define RW_TEXT_R 36.0f
#define RW_TEXT_A 0
#define RW_WORD_Y 238.0f
#define RW_HILO_X 36.0f
#define RW_HILO_A 0
#define RW_HILO_Y 276.0f
#define RW_FEELS_Y 310.0f
#define RW_TIME_R (W - 34.0f)
#define RW_TIME_A 2
#define RW_TIME_Y 40.0f
#define RW_PILL_X 290.0f       // the hours' pill
#define RW_PILL_Y 74.0f
#define RW_PILL_W 184.0f
#define RW_PILL_H 296.0f
#define RW_PILL_R 44.0f
#define RW_COLS 4
#define RW_HROWS 1             // (in rows: the hour at the left, the sky, the degrees at the right)
#define RW_ROW_Y0 (RW_PILL_Y + 38.0f)
#define RW_ROW_STEP 68.0f
#define RW_HTIME_X (RW_PILL_X + 24.0f)
#define RW_HICON_X (RW_PILL_X + 110.0f)
#define RW_HDEG_X (RW_PILL_X + 162.0f)
#define RW_DOTS_Y 378.0f
#define RW_DOT_R 4.0f
#define RW_DOT_STEP 14.0f
// Three looks (7 Dec 2026, the user's pick from web/mockups/watch206-weather10.html — 2 and 3 — next to the pill above;
// picked in the studio, sent in the screen's layers' p3: 0 Pill, 1 Curve, 2 Row): the places of Curve and Row — rw_at
#define RW_LOOKS 1
#define RW_CHART_X 52  // Curve: the temperature's line of the next eight hours under today, captions under it
#define RW_CHART_Y 200
#define RW_CHART_W 398
#define RW_CHART_H 130
#define RW_LINE_X0 14.0f
#define RW_LINE_X1 384.0f
#define RW_LINE_TOP 26.0f
#define RW_LINE_BOTTOM 112.0f
#define RW_LINE_HALF 1.5f
#define RW_MIN_RANGE 6.0f
#define RW_LABEL_X 0.0f
#define RW_LABEL_STEP 0.0f
#define RW_LABEL_Y 0.0f
#define RW_CAP_Y 348.0f      // Curve: the captions
#define RW_ROW_N 5           // Row: five hours, now and every two after it
#define RW_ROWX0 70.0f
#define RW_ROWX_STEP 90.5f
#define RW_RTIME_Y 246.0f
#define RW_RICON_Y 290.0f
#define RW_RDEG_Y 332.0f
#define RW_WARM 0xF4C44Eu    // Curve: the warmest hour's dot
extern const HaloFont gl_w_n26;  // (studio.py: WATCH_FONTS — the watch held wide has them too)
#elif defined(HALO_SQUARE)  // the square, 480 × 480 (variant 4A of web/mockups/square-screens.html): now on top — the sky,
// a 96-px temperature (the passport's), the words at the right — then the next eight hours across the lower half, each
// caption under its hour, the page dots at the bottom
#define RW_CITY_X 16.0f
#define RW_CITY_Y 30.0f
#define RW_ICON_X 58.0f
#define RW_ICON_Y 122.0f
#define RW_TEMP_X 108.0f
#define RW_TEMP_Y 120.0f
#define RW_TEXT_R (W - 16.0f)
#define RW_WORD_Y 98.0f
#define RW_HILO_Y 122.0f
#define RW_FEELS_Y 146.0f
#define RW_TIME_R (W - 16.0f)
#define RW_TIME_Y 30.0f
#define RW_CHART_X 16
#define RW_CHART_Y 216
#define RW_CHART_W 448
#define RW_CHART_H 170
#define RW_LINE_X0 20.0f        // (the line from x 36 to 444 of the screen, y 236 to 366)
#define RW_LINE_X1 428.0f
#define RW_LINE_TOP 20.0f
#define RW_LINE_BOTTOM 150.0f
#define RW_LINE_HALF 2.0f
#define RW_MIN_RANGE 6.0f
#define RW_LABEL_X (RW_CHART_X + RW_LINE_X0)
#define RW_LABEL_STEP ((RW_LINE_X1 - RW_LINE_X0) / (RW_LABELS - 1))  // (a caption every two hours: under its point)
#define RW_LABEL_A 1
#define RW_LABEL_Y 400.0f
#define RW_DOTS_Y 456.0f
#define RW_DOT_R 3.5f
#define RW_DOT_STEP 12.0f
#elif defined(HALO_COMPACT)  // a small rectangle (320 × 480 either way up): the same screen by its own width and height
#define RW_WIDE (HALO_W >= HALO_H)
#define RW_CITY_X 16.0f
#define RW_CITY_Y 40.0f
#define RW_ICON_X 42.0f
#define RW_ICON_Y (RW_WIDE ? 96.0f : 108.0f)
#define RW_TEMP_X 78.0f
#define RW_TEMP_Y (RW_ICON_Y - 4)
#define RW_TEXT_R (W - 16.0f)
#define RW_WORD_Y (RW_ICON_Y - 22)
#define RW_HILO_Y (RW_ICON_Y)
#define RW_FEELS_Y (RW_ICON_Y + 22)
#define RW_TIME_R (W - 14.0f)
#define RW_TIME_Y 22.0f
#define RW_CHART_X 12
#define RW_CHART_Y (RW_WIDE ? 150 : 190)
#define RW_CHART_W (HALO_W - 24)
#define RW_CHART_H (RW_WIDE ? 116 : 200)
#define RW_LINE_X0 8.0f
#define RW_LINE_X1 (RW_CHART_W - 10.0f)
#define RW_LINE_TOP (RW_CHART_H * 0.2f)
#define RW_LINE_BOTTOM (RW_CHART_H * 0.86f)
#define RW_LINE_HALF 1.5f
#define RW_MIN_RANGE 6.0f
#define RW_LABEL_X (RW_CHART_X + RW_LINE_X0)
#define RW_LABEL_STEP ((RW_LINE_X1 - RW_LINE_X0) * 0.93f / (RW_LABELS - 1))
#define RW_LABEL_Y (RW_CHART_Y + RW_CHART_H + 12.0f)
#define RW_DOTS_Y (HALO_H - 13.0f)
#define RW_DOT_R 3.5f
#define RW_DOT_STEP 12.0f
#elif defined(HALO_P4_TALL)  // the 7″ board held tall (600 × 1024), variant 4A of web/mockups/rect-tall.html: now on top —
// the icon and the temperature, under them at the left the sky in words, the high/low and "feels like" — then the line of
// the next eight hours across a tall band, each caption under its hour, the page dots at the bottom
#define RW_CITY_X 32.0f
#define RW_CITY_Y 66.0f
#define RW_ICON_X 102.0f
#define RW_ICON_Y 214.0f
#define RW_TEMP_X 184.0f
#define RW_TEMP_Y 211.0f
#define RW_TEXT_R 36.0f         // the sky in words, the high/low, "feels like": their left end (RW_TEXT_A)
#define RW_TEXT_A 0
#define RW_WORD_Y 352.0f
#define RW_HILO_Y 396.0f
#define RW_FEELS_Y 440.0f
#define RW_TIME_R (W - 32.0f)
#define RW_TIME_Y 43.0f
#define RW_CHART_X 32
#define RW_CHART_Y 530
#define RW_CHART_W 536
#define RW_CHART_H 320
#define RW_LINE_X0 24.0f        // (the line from x 56 to 544 of the screen, y 560 to 820)
#define RW_LINE_X1 512.0f
#define RW_LINE_TOP 30.0f
#define RW_LINE_BOTTOM 290.0f
#define RW_LINE_HALF 2.5f
#define RW_MIN_RANGE 6.0f
#define RW_LABEL_X (RW_CHART_X + RW_LINE_X0)
#define RW_LABEL_STEP ((RW_LINE_X1 - RW_LINE_X0) / (RW_LABELS - 1))  // (a caption every two hours: under its point)
#define RW_LABEL_A 1            // a caption by its middle
#define RW_LABEL_Y 880.0f
#define RW_DOTS_Y 990.0f
#define RW_DOT_R 6.0f
#define RW_DOT_STEP 20.0f
#else
#define RW_CITY_X 40.0f
#define RW_CITY_Y 66.0f
#define RW_ICON_X 100.0f
#define RW_ICON_Y 180.0f
#define RW_TEMP_X 190.0f
#define RW_TEMP_Y 172.0f
#define RW_TEXT_R (W - 40.0f)   // the sky in words and the high/low: their right end
#define RW_WORD_Y 162.0f
#define RW_HILO_Y 206.0f
#define RW_FEELS_Y 250.0f
#define RW_TIME_R (W - 32.0f)   // the time in the corner: its right end
#define RW_TIME_Y 43.0f
#define RW_CHART_X 32
#define RW_CHART_Y 300
#define RW_CHART_W 960
#define RW_CHART_H 240
#define RW_LINE_X0 18.0f        // the line inside the chart's box: the first hour
#define RW_LINE_X1 942.0f       // and the last
#define RW_LINE_TOP 50.0f       // the warmest hour
#define RW_LINE_BOTTOM 210.0f   // and the coldest
#define RW_LINE_HALF 2.5f       // half the line's thickness
#define RW_MIN_RANGE 6.0f       // degrees: a flat day stays a flat line
#define RW_LABEL_X 50.0f
#define RW_LABEL_STEP 215.0f
#define RW_LABEL_Y 553.0f
#define RW_DOTS_Y 584.0f
#define RW_DOT_R 6.0f           // a page's dot
#define RW_DOT_STEP 20.0f
#endif
#ifndef RW_TEXT_A
#define RW_TEXT_A 2  // the words' x — their right end
#endif
#ifndef RW_LABEL_A
#define RW_LABEL_A 0  // the chart's captions' x — their left end
#endif
#ifndef RW_HILO_X
#define RW_HILO_X RW_TEXT_R  // the high/low under the sky in words
#define RW_HILO_A RW_TEXT_A
#endif
#ifndef RW_TIME_A
#define RW_TIME_A 2  // the time in the corner: its right end
#endif
#ifndef RW_DOTS_X
#define RW_DOTS_X CX  // the page dots' middle
#endif
#ifndef RW_PILL_R
#define RW_PILL_R 46.0f
#endif
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
#define RW_HOURS_PILL 1  // the hourly layer is a pill of four hours (the round watch's), not a chart
#endif

#ifdef RW_HOURS_PILL
// The hours' pill (a page each): the degrees of now and the next three hours, their sky; the hours ("Now", "7PM" …)
#ifdef RW_LOOKS
#define RW_HMAX RW_ROW_N
#else
#define RW_HMAX RW_COLS
#endif
static char ww_deg[WX_MAX][RW_HMAX][8], ww_hour[RW_HMAX][16];  // («Сейчас»: 12 bytes)
static float ww_deg_mid;
static uint8_t ww_kind(int page, int j) {  // (j: hours from now)
  const WxDay d = wx_day(page);
  if (!j) return d.kind;
  if (wx_demo >= 0 || !wx_city[page].t0) return d.hour_kind[j < WX_HOURS ? j : WX_HOURS - 1];
  const WxCity &c = wx_city[page];
  int k = 0;
  if (time(nullptr) > (time_t)c.t0) k = (int)((time(nullptr) - (time_t)c.t0) / 3600);
  return c.hk[k + j < WX_AHEAD ? k + j : WX_AHEAD - 1];
}
static char ww_now_h[8];  // this hour ("09:00"): the rows' first in Russian («Сейчас» is wider than their hours' column)
static void ww_fill(int page, int n = RW_COLS, int step = 1) {
  const WxCity &c = wx_city[page];
  int k = 0;
  if (c.t0 && time(nullptr) > (time_t)c.t0) k = (int)((time(nullptr) - (time_t)c.t0) / 3600);
  snprintf(ww_deg[page][0], 8, "%s", wx_now_s[page]);
  strlcpy(ww_hour[0], TR(FL_HOURLY, "Now", "Сейчас"), sizeof(ww_hour[0]));
  int h = 12;
  if (halo_clock_valid()) {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    h = t.tm_hour;
  }
  snprintf(ww_now_h, sizeof ww_now_h, "%02d:00", h);
  for (int j = 1; j < n; j++) {
    const int hh = (h + j * step) % 24;
    if (fc_h24 || lang_ru(FL_HOURLY)) snprintf(ww_hour[j], sizeof(ww_hour[j]), "%02d:00", hh);
    else snprintf(ww_hour[j], sizeof(ww_hour[j]), "%d%s", hh % 12 ? hh % 12 : 12, hh < 12 ? "AM" : "PM");
  }
  for (int j = 1; j < n; j++) {
    const int q = k + j * step;
    const int16_t v = wx_demo >= 0 || !c.t0 ? WX_NONE : c.ht[q < WX_AHEAD ? q : WX_AHEAD - 1];
    wx_deg(ww_deg[page][j], 8, v);
  }
}
#endif

// A screen's look (its layers' p3; 0 — the pill, the way's own) and where a paged layer's parts go in it: the icon, the
// temperature, the sky in words, the high/low, feels like (a — the text's x: 0 its left end, 2 its right end)
enum { RW_PILLV, RW_CURVE, RW_ROWV };
#ifdef RW_LOOKS
static inline int rw_look(const FaceLayer &L) { return L.p3 > 0.5f && L.p3 < 2.5f ? (int)(L.p3 + 0.5f) : RW_PILLV; }
#else
static inline int rw_look(const FaceLayer &) { return RW_PILLV; }
#endif
struct RwSpot {
  float x, y;
  int a;
};
enum { RW_AT_ICON, RW_AT_TEMP, RW_AT_WORD, RW_AT_HILO, RW_AT_FEELS };
static RwSpot rw_at(const FaceLayer &L, int what) {
#ifdef RW_LOOKS
  if (rw_look(L) != RW_PILLV) {  // Curve, Row: today along the top — the sky and the degrees at the left, the words at the right
    static const RwSpot T[] = {{84, 140, 0}, {140, 140, 0}, {W - 36.0f, 112, 2}, {W - 36.0f, 146, 2}, {W - 36.0f, 180, 2}};
    return T[what];
  }
#endif
  switch (what) {
    case RW_AT_ICON: return {RW_ICON_X, RW_ICON_Y, 0};
    case RW_AT_TEMP: return {RW_TEMP_X, RW_TEMP_Y, 0};
    case RW_AT_WORD: return {RW_TEXT_R, RW_WORD_Y, RW_TEXT_A};
    case RW_AT_HILO: return {RW_HILO_X, RW_HILO_Y, RW_HILO_A};
    default: return {RW_TEXT_R, RW_FEELS_Y, RW_TEXT_A};
  }
}

// The next RW_POINTS hours of a page; 0 — no forecast
static uint32_t rw_chart_numbers(int page, float *t) {
  const WxCity &c = wx_city[page];
  if (!c.t0) return 0;
  int k = 0;
  if (time(nullptr) > (time_t)c.t0) k = (int)((time(nullptr) - (time_t)c.t0) / 3600);
  uint32_t sig = 2166136261u;
  for (int i = 0; i < RW_POINTS; i++) {
    const int16_t v = c.ht[k + i < WX_AHEAD ? k + i : WX_AHEAD - 1];
    if (v == WX_NONE) return 0;
    t[i] = v;
    sig = (sig ^ (uint16_t)v) * 16777619u;
  }
  return sig | 1;
}

// Catmull-Rom through the points p[0..n-1] at u (0..n-1), and its slope
static float rw_spline(const float *p, int n, float u, float *slope) {
  int i = (int)u;
  if (i > n - 2) i = n - 2;
  const float f = u - i, a = p[i > 0 ? i - 1 : 0], b = p[i], c = p[i + 1], d = p[i + 2 < n ? i + 2 : n - 1];
  const float c1 = (c - a) / 2, c2 = a - 2.5f * b + 2 * c - d / 2, c3 = (d - a) / 2 + 1.5f * (b - c);
  *slope = c1 + f * (2 * c2 + 3 * f * c3);
  return b + f * (c1 + f * (c2 + f * c3));
}

static void rw_chart_range(const float *t, float &lo, float &hi) {
  lo = hi = t[0];
  for (int i = 1; i < RW_POINTS; i++) lo = fminf(lo, t[i]), hi = fmaxf(hi, t[i]);
  if (hi - lo < RW_MIN_RANGE) {
    const float mid = (lo + hi) / 2;
    lo = mid - RW_MIN_RANGE / 2, hi = mid + RW_MIN_RANGE / 2;
  }
}

static bool rw_chart_bake(HaloMask &m, const float *t) {
  const int w = RW_CHART_W, h = RW_CHART_H, stride = (w + 1) / 2;
  if (!m.bits) {
#ifdef __EMSCRIPTEN__
    m.bits = (const uint8_t *)malloc(stride * h), m.ext = (const uint8_t *)malloc(2 * h);
#else
    m.bits = (const uint8_t *)heap_caps_malloc(stride * h, MALLOC_CAP_SPIRAM);
    m.ext = (const uint8_t *)heap_caps_malloc(2 * h, MALLOC_CAP_SPIRAM);
#endif
    if (!m.bits || !m.ext) {
      free((void *)m.bits), free((void *)m.ext), m = {};
      return false;
    }
    m.w = w, m.h = h, m.ox = m.oy = 0, m.adv = w;
  }
  uint8_t *bits = (uint8_t *)m.bits, *ext = (uint8_t *)m.ext;
  memset(bits, 0, stride * h);
  for (int y = 0; y < h; y++) ext[2 * y] = 1, ext[2 * y + 1] = 0;
  float lo, hi;
  rw_chart_range(t, lo, hi);
  const float to_y = (RW_LINE_BOTTOM - RW_LINE_TOP) / (hi - lo), span = RW_LINE_X1 - RW_LINE_X0;
  for (int x = (int)RW_LINE_X0; x <= (int)RW_LINE_X1; x++) {
    float dv;
    const float v = rw_spline(t, RW_POINTS, (x - RW_LINE_X0) * (RW_POINTS - 1) / span, &dv);
    const float yc = RW_LINE_BOTTOM - (v - lo) * to_y, slope = dv * to_y * (RW_POINTS - 1) / span;
    const float half = RW_LINE_HALF * sqrtf(1 + slope * slope);  // (as thick across the line on a slope too)
    const int y0 = max(0, (int)(yc - half - 1)), y1 = min(h - 1, (int)(yc + half + 1));
    for (int y = y0; y <= y1; y++) {
      const int a = (int)(halo_clamp01(half + 0.5f - fabsf(y + 0.5f - yc)) * 15 + 0.5f);
      if (a <= 0) continue;
      bits[y * stride + x / 2] |= (x & 1) ? a : a << 4;
      if (ext[2 * y] > ext[2 * y + 1]) ext[2 * y] = min(x, 255);
      ext[2 * y + 1] = min(x, 255);  // (255 — to the end of the row: this mask is wider than a byte)
    }
  }
  return true;
}

// Four times a second: at most one chart whose numbers changed (a new hour, new weather)
static void rw_chart_tick() {
#if defined(RW_HOURS_PILL) && !defined(RW_LOOKS)
  return;  // (the hourly layer is a pill here: nothing to bake)
#endif
  static uint32_t at;
  if (halo_ms() - at < 250) return;
  at = halo_ms();
  float t[RW_POINTS];
  for (int k = 0; k < face_scr_n; k++)
    for (int i = 0; i < face_scr[k].n; i++) {
      FaceRun &R = face_scr[k].run[i];
      if (face_scr[k].layers[i].kind != FL_HOURLY || !R.pg) continue;
#ifdef RW_HOURS_PILL
      if (rw_look(face_scr[k].layers[i]) != RW_CURVE) continue;  // (the pill, Row: no line)
#endif
      for (int p = 0; p < wx_pages; p++) {
        WxRun &w = R.pg[p];
        const uint32_t sig = rw_chart_numbers(p, t);
        if (sig == w.chart_sig) continue;
        if (!sig || rw_chart_bake(w.chart, t)) w.chart_sig = sig;
        return;
      }
    }
}

// Text by the middle of its letters; align: 0 — x is its left end, 2 — its right end
static void rw_text(HaloItem &it, const HaloFont &f, const char *s, float mid, int align, float x, float y, float sc,
                    uint32_t color, float alpha, const HaloItem *on, int sp) {
  it.kind = HI_TEXT, it.font = &f, it.text = s, it.align = align, it.color = color, it.on = on, it.on_black = true;
  it.x = x, it.y = y + (f.line / 2.0f - mid) * sc, it.scale = sc, it.alpha = alpha, it.spacing = sp;
}

static void wx_layout_page(const FaceScreen &S, int i, int page, const WxPageView &P, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  if (!R.pg) return;
  WxRun &w = R.pg[page];
  const float s = P.s, k = P.k * a;
  switch (L.kind) {
    case FL_CITY: {
#ifdef HALO_WATCH_WIDE  // the city is the screen's name: the top line's (apphead.h) — the gallery's title font and place
      static float mid = -1;
      if (mid < 0) mid = halo_text_mid(RG_FONT_TITLE, AH_MID_TEXT);
      rw_text(w.it[0], RG_FONT_TITLE, wx_city[page].name, mid, 0, P.X(RG_TITLE_X + L.dx), P.Y(RG_TITLE_Y + L.dy), s, GL_TEXT, k,
              &halo_black, 0);
#else
      rw_text(w.it[0], *L.font, wx_city[page].name, R.mid, 0, P.X(RW_CITY_X + L.dx), P.Y(RW_CITY_Y + L.dy), s, L.color, k,
              &halo_black, L.spacing);
#endif
      halo_view_commit(w.it[0], v);
      break;
    }
    case FL_WXTEMP: {
      HaloRoll &r = *w.roll;
      const RwSpot at = rw_at(L, RW_AT_TEMP);
      halo_roll_layout(r, at.x + L.dx, at.y + L.dy, L.color, k, &halo_black, P.pv);
      break;
    }
    case FL_WXICON: {
      if (!L.icons) return;
      const RwSpot at = rw_at(L, RW_AT_ICON);
      image_at(w.it[0], *L.icons[wx_day(page).kind], P.X(at.x + L.dx), P.Y(at.y + L.dy), s, k);
      halo_view_commit(w.it[0], v);
      break;
    }
    case FL_WXHILO: {
      const RwSpot a0 = rw_at(L, RW_AT_WORD), a1 = rw_at(L, RW_AT_HILO);
      rw_text(w.it[0], *L.font, wx_word_s[page], R.mid, a0.a, P.X(a0.x + L.dx), P.Y(a0.y + L.dy), s, L.color,
              k, &halo_black, L.spacing);
      rw_text(w.it[1], *L.font, wx_hl_s[page], R.mid, a1.a, P.X(a1.x + L.dx), P.Y(a1.y + L.dy), s, L.color2,
              k, &halo_black, L.spacing);
      halo_view_commit(w.it[0], v), halo_view_commit(w.it[1], v);
      break;
    }
    case FL_FEELS: {
      const RwSpot at = rw_at(L, RW_AT_FEELS);
      rw_text(w.it[0], *L.font, wx_feels_s[page], R.mid, at.a, P.X(at.x + L.dx), P.Y(at.y + L.dy), s,
              L.color, k, &halo_black, L.spacing);
      halo_view_commit(w.it[0], v);
      break;
    }
    case FL_HOURLY: {
#ifdef RW_LOOKS
      if (rw_look(L) == RW_ROWV) {  // five columns along the bottom, no pill: the hour, the sky, the degrees
        HaloItem &pl = w.it[0];
        pl.alpha = 0, halo_view_commit(pl, v);
        if (!ww_deg_mid) ww_deg_mid = halo_text_mid(gl_w_n26, "0123456789");
        ww_fill(page, RW_ROW_N, 2);
        for (int j = 0; j < RW_ROW_N; j++) {
          const float cx = RW_ROWX0 + j * RW_ROWX_STEP + L.dx;
          rw_text(w.it[1 + j], *L.font, ww_hour[j], R.mid, 1, P.X(cx), P.Y(RW_RTIME_Y + L.dy), s, j ? L.color2 : GL_TEXT, k,
                  &halo_black, L.spacing);
          if (L.icons) image_at(w.it[1 + RW_ROW_N + j], *L.icons[ww_kind(page, 2 * j)], P.X(cx), P.Y(RW_RICON_Y + L.dy), s, k);
          else w.it[1 + RW_ROW_N + j].alpha = 0;
          rw_text(w.it[1 + 2 * RW_ROW_N + j], gl_w_n26, ww_deg[page][j], ww_deg_mid, 1, P.X(cx), P.Y(RW_RDEG_Y + L.dy), s,
                  GL_TEXT, k, &halo_black, 0);
          for (int q = 0; q < 3; q++) halo_view_commit(w.it[1 + q * RW_ROW_N + j], v);
        }
        break;
      }
      if (rw_look(L) == RW_CURVE) {  // the line (a baked mask), its captions, a dot on now and on the warmest hour
        HaloItem &c = w.it[0];
        c.kind = HI_MASK, c.mask = &w.chart, c.color = GL_TEXT, c.on_black = true, c.on = &halo_black;
        c.x = P.X(RW_CHART_X + RW_CHART_W / 2.0f + L.dx), c.y = P.Y(RW_CHART_Y + RW_CHART_H / 2.0f + L.dy), c.scale = s;
        c.alpha = w.chart.bits && w.chart_sig ? k : 0;
        c.v = (w.chart_sig & 255) / 256.0f;
        halo_view_commit(c, v);
        const float span = RW_LINE_X1 - RW_LINE_X0, x0 = RW_CHART_X + RW_LINE_X0 + L.dx;
        ww_fill(page, RW_LABELS, 2);  // (the captions as the pill's: "Now", "8PM" — every two hours, under their points)
        for (int j = 0; j < RW_LABELS; j++) {
          rw_text(w.it[1 + j], *L.font, ww_hour[j], R.mid, 1, P.X(x0 + j * span / (RW_LABELS - 1)), P.Y(RW_CAP_Y + L.dy), s,
                  j ? L.color2 : GL_TEXT, k, &halo_black, L.spacing);
          halo_view_commit(w.it[1 + j], v);
        }
        static char warm_s[WX_MAX][8];
        float t[RW_POINTS], lo = 0, hi = 1;
        const bool has = rw_chart_numbers(page, t) && w.chart_sig;
        int top = 0;
        if (has) {
          rw_chart_range(t, lo, hi);
          for (int q = 1; q < RW_POINTS; q++)
            if (t[q] > t[top]) top = q;
        }
        const float y0 = RW_CHART_Y + L.dy, to_y = (RW_LINE_BOTTOM - RW_LINE_TOP) / (hi - lo);
        const float ya = has ? y0 + RW_LINE_BOTTOM - (t[0] - lo) * to_y : y0, yb = has ? y0 + RW_LINE_BOTTOM - (t[top] - lo) * to_y : y0;
        const float xb = x0 + top * span / (RW_POINTS - 1);
        for (int d = 0; d < 2; d++) {  // now, the warmest (none when now is the warmest)
          HaloItem &q = w.it[1 + RW_LABELS + d];
          q.kind = HI_CIRCLE, q.r = 6, q.scale = s, q.on_black = true, q.color = d ? RW_WARM : GL_TEXT;
          q.x = P.X(d ? xb : x0), q.y = P.Y(d ? yb : ya);
          q.alpha = has && (!d || top) ? k : 0;
          halo_view_commit(q, v);
        }
        HaloItem &tl = w.it[3 + RW_LABELS];
        if (has) wx_deg(warm_s[page], 8, (int16_t)t[top]);
        else warm_s[page][0] = 0;
        if (!ww_deg_mid) ww_deg_mid = halo_text_mid(gl_w_n26, "0123456789");
        rw_text(tl, gl_w_n26, warm_s[page], ww_deg_mid, 1, P.X(xb), P.Y(yb - 28), s, GL_TEXT, has && top ? k : 0, &halo_black, 0);
        halo_view_commit(tl, v);
        break;
      }
#endif
#ifdef RW_HOURS_PILL
      {  // the pill, and in it four columns: the degrees, the sky, the hour (held wide — four rows)
        HaloItem &pl = w.it[0];
        const float px = RW_PILL_X + L.dx, py = RW_PILL_Y + L.dy;
        pl.kind = HI_RRECT, pl.x = P.X(px + RW_PILL_W / 2), pl.y = P.Y(py + RW_PILL_H / 2), pl.w = RW_PILL_W, pl.h = RW_PILL_H;
        pl.r = RW_PILL_R, pl.scale = s, pl.color = L.color, pl.alpha = k, pl.on_black = true, pl.on = nullptr;
        halo_view_commit(pl, v);
        if (!ww_deg_mid) ww_deg_mid = halo_text_mid(gl_w_n26, "0123456789");
        ww_fill(page);
#ifdef RW_HROWS
        for (int j = 0; j < RW_COLS; j++) {
          const float y = RW_ROW_Y0 + j * RW_ROW_STEP + L.dy;
          rw_text(w.it[1 + j], gl_w_n26, ww_deg[page][j], ww_deg_mid, 2, P.X(RW_HDEG_X + L.dx), P.Y(y), s, GL_TEXT, k, &pl, 0);
          if (L.icons) image_at(w.it[1 + RW_COLS + j], *L.icons[ww_kind(page, j)], P.X(RW_HICON_X + L.dx), P.Y(y), s, k);
          else w.it[1 + RW_COLS + j].alpha = 0;
          rw_text(w.it[1 + 2 * RW_COLS + j], *L.font, !j && lang_ru(FL_HOURLY) ? ww_now_h : ww_hour[j], R.mid, 0, P.X(RW_HTIME_X + L.dx), P.Y(y), s,
                  j ? L.color2 : GL_TEXT, k, &pl, L.spacing);
          for (int q = 0; q < 3; q++) halo_view_commit(w.it[1 + q * RW_COLS + j], v);
        }
#else
        for (int j = 0; j < RW_COLS; j++) {
          const float cx = RW_COL_X0 + j * RW_COL_STEP + L.dx;
          rw_text(w.it[1 + j], gl_w_n26, ww_deg[page][j], ww_deg_mid, 1, P.X(cx), P.Y(RW_HDEG_Y + L.dy), s, GL_TEXT, k, &pl, 0);
          if (L.icons) image_at(w.it[1 + RW_COLS + j], *L.icons[ww_kind(page, j)], P.X(cx), P.Y(RW_HICON_Y + L.dy), s, k);
          else w.it[1 + RW_COLS + j].alpha = 0;
          rw_text(w.it[1 + 2 * RW_COLS + j], *L.font, ww_hour[j], R.mid, 1,
                  P.X(cx), P.Y(RW_HTIME_Y + L.dy), s, L.color2, k, &pl, L.spacing);
          for (int q = 0; q < 3; q++) halo_view_commit(w.it[1 + q * RW_COLS + j], v);
        }
#endif
        break;
      }
#endif
      HaloItem &c = w.it[0];
      c.kind = HI_MASK, c.mask = &w.chart, c.color = L.color, c.on_black = true, c.on = &halo_black;
      c.x = P.X(RW_CHART_X + RW_CHART_W / 2.0f + L.dx), c.y = P.Y(RW_CHART_Y + RW_CHART_H / 2.0f + L.dy), c.scale = s;
      c.alpha = w.chart.bits && w.chart_sig ? k : 0;
      c.v = (w.chart_sig & 255) / 256.0f;  // (not used by a mask: new numbers in the same memory must redraw it)
      halo_view_commit(c, v);
      for (int j = 0; j < RW_LABELS; j++) {
        rw_text(w.it[1 + j], *L.font, rw_label[j], R.mid, RW_LABEL_A, P.X(RW_LABEL_X + j * RW_LABEL_STEP + L.dx), P.Y(RW_LABEL_Y + L.dy),
                s, L.color2, k, &halo_black, L.spacing);
        halo_view_commit(w.it[1 + j], v);
      }
      break;
    }
  }
}

#ifdef HALO_WATCH_WIDE
static bool ah_owns(const FaceScreen &S);  // (apphead.h: an app that draws the top line itself — no second time)
#endif
// The layers that do not page: the time in the corner, the page dots in a row
static void wx_layout_static(const FaceScreen &S, int i, float a, const HaloView &v0) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  HaloView v = v0;
  v.x += L.dx * v0.s, v.y += L.dy * v0.s;
  if (L.kind == FL_ARC) {
    HaloItem &c = R.pill;
#ifdef HALO_WATCH_WIDE
    if (!L.font || ah_owns(S)) {
#else
    if (!L.font) {
#endif
      c.alpha = 0, halo_view_commit(c, v);
      return;
    }
    // On a list it goes up and fades as the page scrolls (gallery_rect.h: tt_k)
    const float k = S.gal && S.gal->list.n ? S.gal->tt_k : 1, y = RW_TIME_Y - 24 * DP * (1 - k);
    rw_text(c, *L.font, wx_time, R.mid, RW_TIME_A, RW_TIME_R, y, 1, L.color, k > 0.02f ? k * a : 0, &halo_black, L.spacing);
    R.ax = RW_TIME_R + L.dx, R.ay = RW_TIME_Y + L.dy;
    halo_view_commit(c, v);
    return;
  }
  if (L.kind != FL_DOTS || !R.pg) return;
  HaloItem *it = R.pg[0].it;
  const float pos = S.pager.x, P = halo_nav_pull(), lift = 26 * (1 - expf(-P / 140)), stretch = 30 * (1 - expf(-P / 120));
  const int n = screen_pages(S);
  if (n < 2) a = 0;
  float dx0 = RW_DOTS_X;  // (the Steps screen's pages: in the middle)
  for (int j = 0; j < S.n; j++)
    if (S.layers[j].kind == FL_STCHART) dx0 = CX;
  const float step = RW_DOT_STEP, x0 = dx0 - step * (n - 1) / 2, y = RW_DOTS_Y - lift;
  for (int d = 0; d < WX_MAX; d++) {
    HaloItem &q = it[d];
    q.kind = HI_CIRCLE, q.x = x0 + d * step, q.y = y, q.r = RW_DOT_R, q.scale = 1, q.color = L.color2;
    q.alpha = d < n ? 0.3f * a : 0, q.on_black = true;
    halo_view_commit(q, v);
  }
  const float pc = n > 1 ? halo_clamp01(pos / (n - 1)) * (n - 1) : 0;
  const int i0 = (int)pc;
  const float fr = pc - i0, head = fminf(1, fr * 2), tail = fmaxf(0, fr * 2 - 1);
  const float xa = x0 + (i0 + tail) * step, xb = x0 + (i0 + head) * step;
  const bool pulled = stretch > 0.3f;
  HaloItem &worm = it[WX_MAX], &pull = it[WX_MAX + 1];
  worm.kind = HI_RRECT, worm.x = (xa + xb) / 2, worm.y = y, worm.w = 2 * RW_DOT_R + xb - xa, worm.h = 2 * RW_DOT_R, worm.r = RW_DOT_R, worm.scale = 1;
  worm.color = L.color, worm.alpha = pulled ? 0 : a, worm.on_black = true;
  halo_view_commit(worm, v);
  pull.kind = HI_RRECT, pull.x = x0 + lroundf(pc) * step, pull.y = y - stretch / 2, pull.w = 2 * RW_DOT_R, pull.h = 2 * RW_DOT_R + stretch;
  pull.r = RW_DOT_R, pull.scale = 1, pull.color = L.color, pull.alpha = pulled ? a : 0, pull.on_black = true;
  halo_view_commit(pull, v);
  R.ax = RW_DOTS_X + L.dx, R.ay = RW_DOTS_Y + L.dy;
}

static void wx_draw_page(const FaceScreen &S, int i, int page) {
  const FaceRun &R = S.run[i];
  if (!R.pg) return;
  const WxRun &w = R.pg[page];
  switch (S.layers[i].kind) {
    case FL_WXTEMP:
      halo_roll_draw(*w.roll);
      break;
    case FL_WXHILO:
      halo_item_draw(w.it[0]), halo_item_draw(w.it[1]);
      break;
    case FL_HOURLY:
#ifdef RW_LOOKS
      if (rw_look(S.layers[i]) == RW_ROWV) {
        for (int j = 1; j <= 3 * RW_ROW_N; j++) halo_item_draw(w.it[j]);
        break;
      }
      if (rw_look(S.layers[i]) == RW_CURVE) {
        for (int j = 0; j <= 3 + RW_LABELS; j++) halo_item_draw(w.it[j]);
        break;
      }
#endif
#ifdef RW_HOURS_PILL
      for (int j = 0; j <= 3 * RW_COLS; j++) halo_item_draw(w.it[j]);
#else
      for (int j = 0; j <= RW_LABELS; j++) halo_item_draw(w.it[j]);
#endif
      break;
    default:
      halo_item_draw(w.it[0]);
  }
}

// Where a paged layer is (its anchor, page `page`) and what it covers: for the editor's frame and for overlaps
static void wx_place(const FaceScreen &S, int i, int page, float *box, float &ax, float &ay) {
  const FaceLayer &L = S.layers[i];
  const FaceRun &R = S.run[i];
  const WxRun &w = R.pg[page];
  switch (L.kind) {
#ifdef HALO_WATCH_WIDE
    case FL_CITY: ax = RG_TITLE_X, ay = RG_TITLE_Y; break;
#else
    case FL_CITY: ax = RW_CITY_X, ay = RW_CITY_Y; break;
#endif
    case FL_WXTEMP: ax = rw_at(L, RW_AT_TEMP).x, ay = rw_at(L, RW_AT_TEMP).y; break;
    case FL_WXICON: ax = rw_at(L, RW_AT_ICON).x, ay = rw_at(L, RW_AT_ICON).y; break;
    case FL_WXHILO: ax = rw_at(L, RW_AT_WORD).x, ay = (rw_at(L, RW_AT_WORD).y + rw_at(L, RW_AT_HILO).y) / 2; break;
    case FL_FEELS: ax = rw_at(L, RW_AT_FEELS).x, ay = rw_at(L, RW_AT_FEELS).y; break;
    default: ax = RW_CHART_X + RW_CHART_W / 2.0f, ay = RW_CHART_Y + RW_CHART_H / 2.0f;
  }
  ax += L.dx, ay += L.dy;
  box[0] = box[1] = 0, box[2] = box[3] = -1;
  if (L.kind == FL_WXTEMP) {
    for (int c = 0; c < w.roll->n; c++) box_add(box, w.roll->c[c].in), box_add(box, w.roll->c[c].out);
  } else {
    for (const HaloItem &it : w.it) box_add(box, it);
  }
}
