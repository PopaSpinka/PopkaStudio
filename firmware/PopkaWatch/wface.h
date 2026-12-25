// wface.h — watch face parts (Layers → Watch faces, 4 Dec 2026): the pieces the user picked from the ten faces of
// web/mockups/watch206-faces-wide10.html (the 2.06 held wide, 502 × 410), each a layer of its own to put together on a
// face. One layer kind (FL_WFACE), which part — p2:
//   WF_WXROW     face 1: the sky's line icon, "−3°", "Snow" in a row
//   WF_BATPILL   face 1: the battery as an outlined pill with its fill, "86%"
//   WF_WXSTACK   face 2: the icon and big light degrees, the sky's word under them
//   WF_DATESTACK face 2: "28 Aug", the day of the week under it
//   WF_PXCLOCK   face 3: the time of 5 × 7 squares
//   WF_PXDATE    face 3: "FRI 28.08" in a mono font
//   WF_PXBAT     face 3: ten cells of the battery, "86%"
//   WF_PXWX      face 3: the sky in squares and the degrees in squares (no word)
//   WF_DATELINE  face 4: "Friday" bold, "28 August" dim, one line
//   WF_FRAME     face 8: the battery as a line round the glass (its corners: 9 px inside the glass's R114)
//   WF_PCT       face 8: the battery's percent alone
//   WF_WCLOCK    face 8: the time in wide light digits
// and the four styles picked the same day from web/mockups/watch206-faces-styles10.html (1 cyberpunk, 2 green terminal,
// 3 dots and glyphs, 4 neon sign), a part each piece:
//   WF_CY*  cyberpunk: the leaning clock with its magenta double (a glitch of three jumps every 5 s), the date on a cut
//           plaque, the battery's cells, the weather on a cut plaque, "SYS//OK" with a blinking block
//   WF_TM*  terminal: the tabs, the mono clock with a cursor blinking once a second, the rows DATE, WX, PWR
//   WF_DT*  dots and glyphs: the time of round dots, the date, the percent, the glyph strips (the long one — the
//           battery, the short one breathes in four steps, the red dot blinks — drawn by wfglyph.h), the weather in dots, the
//           sky's word
//   WF_NN*  neon sign: tube letters (outlines with a glow baked into the font: halo_assets.py +tube) — the clock (its
//           last digit flickers now and then), the date, the weather, the battery
// and the fourteen faces of dots, strips and glyphs (24 Dec 2026): their 35 pieces — wfglyph.h (from WF_DOTTIME on).
// What moves steps a few times a second at most, in a small place, and stands still in Always On and on the way there
// (fc_calm) — as the stars and the agent do.
// The layer (FaceLayer): dx, dy — moved from the screen's middle; k — its size; color — its ink, color2 — the dim ink
// (the frame's track), color3 — the accent (the frame's line, the cells, the pixel sky, the percent); p2 — the part.
// Light for the watch: Halo's items (only what changed goes to the panel), its numbers are read once a second, nothing
// moves by itself — the face is redrawn when the minute, the weather or the battery changes. It reads the clock, the
// weather the firmware already has (weather.h) and the power chip's battery (halo_battery): no wake-ups, no radio of
// its own. Fonts: studio.py WATCH_APP_FONTS["wface"] (gl_wf_*); a piece of wfglyph.h with letters — its layer's own font.
// Included from face.h (HAS_WFACE: FN_WFACE in config.h — a project with the layer; the editor's page always).

enum : uint8_t { WF_WXROW, WF_BATPILL, WF_WXSTACK, WF_DATESTACK, WF_PXCLOCK, WF_PXDATE, WF_PXBAT, WF_PXWX, WF_DATELINE,
                 WF_FRAME, WF_PCT, WF_WCLOCK,
                 WF_CYCLOCK, WF_CYDATE, WF_CYBAT, WF_CYWX, WF_CYDECO, WF_TMTABS, WF_TMCLOCK, WF_TMDATE, WF_TMWX, WF_TMPWR,
                 WF_DTCLOCK, WF_DTDATE, WF_DTPCT, WF_DTGLYPH, WF_DTWX, WF_DTWORD, WF_NNCLOCK, WF_NNDATE, WF_NNWX, WF_NNBAT,
                 // (wfglyph.h: the clocks, the dates, the weather, the battery, the rest)
                 WF_DOTTIME, WF_TALLTIME, WF_THINTIME, WF_COIL, WF_ARROWS, WF_STARCLOCK, WF_ORBITS, WF_HANDS, WF_TILETIME,
                 WF_DOTLINE, WF_TEXTDATE, WF_RIMWEEK, WF_DISCDATE, WF_MONTH, WF_DOTSKY, WF_LINESKY, WF_TILESKY, WF_DISCDEG,
                 WF_SLASHBAT, WF_SQBAT, WF_RIMBAT, WF_RINGBAT, WF_PLANETBAT, WF_STARBAT, WF_ORBBAT, WF_RIMDOTS, WF_TILEBAT,
                 WF_RIMHOURS, WF_HILL, WF_DAYRIM, WF_SECONDS, WF_RIBBON, WF_ORBSUN, WF_PLANET, WF_NIGHTSKY,
                 WF_PARTS };
// Which of them this firmware has (FN_WFACE): 1 — those above with their twenty fonts (0.5 MB), 2 — wfglyph.h's (with
// WF_DTGLYPH: it has no letters), 3 — both
#ifdef __EMSCRIPTEN__
#define WF_LETTERS 1
#define WF_GLYPHS 1
#else
#define WF_LETTERS (FN_WFACE & 1)
#define WF_GLYPHS (FN_WFACE & 2)
#endif
static const uint8_t WF_ITEMS[WF_DOTTIME] = {3, 5, 3, 2, 110, 1, 11, 120, 2, 16, 1, 1,
                                           2, 7, 9, 8, 2, 8, 2, 2, 3, 12, 110, 1, 1, 0, 70, 1, 2, 1, 2, 5};
static const uint32_t WF_OFF = 0x2A2823, WF_GREEN = 0x6DD58C, WF_RED = 0xFF6B5E;
// The Dock (power.h: Always On with the cable's power): every part in one colour. dock_k: 0 — the parts' own colours …
// 1 — the dock's; a colour keeps its brightness (its brightest channel): white — the dock's colour in full, grey —
// dimmer, black stays black. Whole numbers only: it runs for every item of every frame
static float dock_k;
static volatile uint32_t dock_col = 0xFF453A;
static inline uint32_t wf_tint(uint32_t c) {
  if (dock_k <= 0) return c;
  const int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, m = (r > g ? (r > b ? r : b) : (g > b ? g : b)) * 257;
  const uint32_t d = dock_col;
  const int k = (int)(dock_k * 256), tr = (int)(d >> 16 & 255) * m >> 16, tg = (int)(d >> 8 & 255) * m >> 16, tb = (int)(d & 255) * m >> 16;
  return (uint32_t)(r + ((tr - r) * k >> 8)) << 16 | (uint32_t)(g + ((tg - g) * k >> 8)) << 8 | (uint32_t)(b + ((tb - b) * k >> 8));
}
#if WF_LETTERS
extern const HaloFont gl_wf_t27, gl_wf_b26, gl_wf_b34, gl_wf_n50, gl_wf_t22, gl_wf_m23, gl_wf_n20, gl_wf_w94, gl_wf_ic34,
    gl_wf_ic46, gl_wf_cy172, gl_wf_cy21, gl_wf_cy25, gl_wf_m17, gl_wf_m19, gl_wf_m122, gl_wf_m21, gl_wf_nn146, gl_wf_nn30,
    gl_wf_nn34;  // (studio.py WATCH_APP_FONTS)
enum : uint8_t { WFF_T27, WFF_B26, WFF_B34, WFF_N50, WFF_T22, WFF_M23, WFF_N20, WFF_W94, WFF_CY172, WFF_CY21, WFF_CY25,
                 WFF_M17, WFF_M19, WFF_M122, WFF_M21, WFF_NN146, WFF_NN30, WFF_NN34, WFF_N };
static const HaloFont *const WF_FONT[WFF_N] = {&gl_wf_t27, &gl_wf_b26, &gl_wf_b34, &gl_wf_n50, &gl_wf_t22, &gl_wf_m23,
                                               &gl_wf_n20, &gl_wf_w94, &gl_wf_cy172, &gl_wf_cy21, &gl_wf_cy25, &gl_wf_m17,
                                               &gl_wf_m19, &gl_wf_m122, &gl_wf_m21, &gl_wf_nn146, &gl_wf_nn30, &gl_wf_nn34};
// (a font of digits alone: its middle is measured by digits)
static const bool WF_DIGITS[WFF_N] = {0, 0, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1};
static float wf_mid[WFF_N], wf_ic_mid[2];
static bool wf_mids;
#endif

// The sky: partly, clear, cloudy, rain, snow — Material Symbols' outlined glyphs (gl_wf_ic*), the word
enum : uint8_t { WFS_PARTLY, WFS_SUN, WFS_CLOUD, WFS_RAIN, WFS_SNOW, WFS_N };
static const char *const WF_SKY_IC[WFS_N] = {"\xEF\x85\xB2", "\xEE\xA0\x9A", "\xEF\x85\x9C", "\xEF\x85\xB6", "\xEE\x8B\x8D"};
static const char *const WF_SKY_WORD[WFS_N] = {"Partly", "Clear", "Cloudy", "Rain", "Snow"};
static const char *const WF_DOW[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *const WF_DOW3[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char *const WF_MON3[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
static const char *const WF_SKY_CAPS[WFS_N] = {"PARTLY", "CLEAR", "CLOUDY", "RAIN", "SNOW"};
static const char *const WF_MON[12] = {"January", "February", "March", "April", "May", "June", "July", "August",
                                       "September", "October", "November", "December"};
// the same in Russian (lang.h: TR — the layer's language; the short days and months — lang.h RU_WD2, RU_MON3)
static const char *const WF_SKY_WORD_RU[WFS_N] = {"Облачно", "Ясно", "Пасмурно", "Дождь", "Снег"};
static const char *const WF_SKY_CAPS_RU[WFS_N] = {"ОБЛАЧНО", "ЯСНО", "ПАСМУРНО", "ДОЖДЬ", "СНЕГ"};
static const char *const WF_DOW_RU[7] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
static inline const char *wf_sky_word(int k) { return TR(FL_WFACE, WF_SKY_WORD[k], WF_SKY_WORD_RU[k]); }
static inline const char *wf_sky_caps(int k) { return TR(FL_WFACE, WF_SKY_CAPS[k], WF_SKY_CAPS_RU[k]); }
static inline const char *wf_dow(int d) { return TR(FL_WFACE, WF_DOW[d], WF_DOW_RU[d]); }
static inline const char *wf_dow3(int d) { return TR(FL_WFACE, WF_DOW3[d], RU_WD2[d]); }
static inline const char *wf_mon3(int m) { return TR(FL_WFACE, WF_MON3[m], RU_MON3[m]); }

#if WF_LETTERS
// 5 × 7 glyphs of squares (a row a string, '#' — a square): the digits, ':', the minus, the plus, the degree
static const char *const WF_PX_DIGIT[10][7] = {
    {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."}, {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."},
    {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}, {"####.", "....#", "....#", ".###.", "....#", "....#", "####."},
    {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}, {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."},
    {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}, {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."},
    {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}, {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}};
static const char *const WF_PX_COLON[7] = {".", ".", "#", ".", "#", ".", "."};
static const char *const WF_PX_MINUS[7] = {"...", "...", "...", "###", "...", "...", "..."};
static const char *const WF_PX_DEG[7] = {".#.", "#.#", ".#.", "...", "...", "...", "..."};
// the sky in squares: rows of up to 11 (nullptr ends)
static const char *const WF_PX_SKY[WFS_N][10] = {
    {"......#..#.", ".......##..", "....######.", "...#####...", ".#########.", "###########", "###########", ".#########.", nullptr},
    {"....#....", ".#.....#.", "...###...", "..#####..", "#.#####.#", "..#####..", "...###...", ".#.....#.", "....#....", nullptr},
    {"....###....", "...#####...", ".#########.", "###########", "###########", ".#########.", nullptr},
    {"....###....", "...#####...", ".#########.", "###########", ".#########.", "...........", "..#..#..#..", ".#..#..#...", nullptr},
    {"....###....", "...#####...", ".#########.", "###########", ".#########.", "...........", "..#...#...#", "...........", "#...#...#..", nullptr}};
#endif

// What the parts show now: read once a second for all of them
struct WfNow {
  uint32_t at;  // (the second it was read: time())
  struct tm t;
  int8_t pct;   // -1 — no number yet
  bool chg;
  uint8_t sky;
  char deg[8];  // "-3°", "--°"
  // (wfglyph.h: the seconds, the hour with its minutes, the sun)
  uint32_t sec_ms;       // the frames' clock at this second's start
  int sec;
  float hr, rise, set;   // the hour now, the sunrise and the sunset where the watch is, by the clock on the wall
  bool day;
  float part;            // how much of the day (at night — of the night) is gone: 0 … 1
};
static WfNow wf_now;
#ifdef __EMSCRIPTEN__
static int wf_made_up = 86;  // the page's battery, % (under 0 — so much and charging): the command wface
static void wf_command(const char *a) { wf_made_up = *a ? atoi(a) : 86, wf_now.at = 0; }
#endif
#if WF_GLYPHS
// When the sun rises and sets today at the weather's first city: the day of the year and the place on the globe, good to a
// few minutes; once a day. No city yet — New York's latitude, noon at twelve
static void wf_sun(time_t now) {
  static int32_t of = -1;
  static float at_lat, at_lon;
  const struct tm &t = wf_now.t;
  float lat = 40.7f, lon = 1000;
#ifndef __EMSCRIPTEN__  // (the editor's page: a made-up day)
  if (wx_city[0].lat != 0 || wx_city[0].lon != 0) lat = wx_city[0].lat, lon = wx_city[0].lon;
#endif
  const int32_t day = (t.tm_year * 366 + t.tm_yday) * 2 + (t.tm_isdst > 0);
  if (day == of && lat == at_lat && lon == at_lon) return;
  of = day, at_lat = lat, at_lon = lon;
  const float B = 2 * HALO_PI * (t.tm_yday - 80) / 365, late = 9.87f * sinf(2 * B) - 7.53f * cosf(B) - 1.5f * sinf(B);  // (min)
  float noon = 12 + (t.tm_isdst > 0) - late / 60;
  if (lon <= 180) {  // (the clock's offset from Greenwich)
    struct tm g;
    gmtime_r(&now, &g);
    int off = (t.tm_hour - g.tm_hour) * 60 + t.tm_min - g.tm_min;
    if (t.tm_yday != g.tm_yday) off += (t.tm_year != g.tm_year ? t.tm_year > g.tm_year : t.tm_yday > g.tm_yday) ? 1440 : -1440;
    noon = 12 - lon / 15 + off / 60.0f - late / 60;
  }
  const float lat_r = fmaxf(-65, fminf(65, lat)) * (HALO_PI / 180);  // (nearer the poles there are days with no sunset)
  const float decl = -23.44f * (HALO_PI / 180) * cosf(2 * HALO_PI / 365 * (t.tm_yday + 11));
  const float half = acosf(fmaxf(-1, fminf(1, -tanf(lat_r) * tanf(decl)))) * (12 / HALO_PI) + 0.08f;  // (the disc, the air: 5 min)
  wf_now.rise = fmaxf(0.1f, fminf(23, noon - half)), wf_now.set = fmaxf(wf_now.rise + 0.5f, fminf(23.9f, noon + half));
}
static float wf_seconds(uint32_t ms) {  // this minute's seconds with their part (ms — the frames' clock now)
  const uint32_t d = ms - wf_now.sec_ms;
  return wf_now.sec + (d < 999 ? d * 0.001f : 0.999f);
}
#endif
// Read again once a real second, by the wall clock — not by halo_ms: that is the frames' clock, it steps at most 0.1 s a
// frame, and Always On draws a frame or two a minute — the minute was read again only every ~10 minutes (10 Dec 2026,
// on the hand: Always On showed :33 at :40, a tap brought :40; the log: most minute wake-ups drew nothing)
static void wf_read() {
  const time_t now = time(nullptr);
  if (wf_now.at && (time_t)wf_now.at == now) return;
  const int was = wf_now.at ? wf_now.t.tm_min : -1;
  wf_now.at = (uint32_t)now ? (uint32_t)now : 1;
  localtime_r(&now, &wf_now.t);
#if WF_GLYPHS
  wf_sun(now);
  wf_now.sec = wf_now.t.tm_sec, wf_now.sec_ms = halo_ms();
  wf_now.hr = wf_now.t.tm_hour + wf_now.t.tm_min / 60.0f;
  const float hr = wf_now.hr, up = wf_now.rise, down = wf_now.set;
  wf_now.day = hr >= up && hr < down;
  wf_now.part = wf_now.day ? (hr - up) / (down - up) : (hr < down ? hr + 24 - down : hr - down) / (24 - down + up);
#endif
  if (fc_calm && was >= 0 && was != wf_now.t.tm_min) fc_aod_shown++;  // (Always On's check: face.h)
#ifdef __EMSCRIPTEN__
  wf_now.pct = abs(wf_made_up), wf_now.chg = wf_made_up < 0;  // (the editor's made-up battery)
#else
  const HaloBattery b = halo_battery();  // (the power chip's last reading: no bus traffic of its own)
  wf_now.pct = b.ok && b.percent >= 0 ? (b.percent > 100 ? 100 : b.percent) : -1, wf_now.chg = b.charging;
#endif
  const WxDay d = wx_day(0);
  wx_deg(wf_now.deg, sizeof wf_now.deg, d.now);
  bool snow = false;
#if WX_MORE
  snow = wx_demo < 0 && wx_pages > 0 && wx_city[0].snow;
#endif
  wf_now.sky = snow ? WFS_SNOW : d.kind == WX_SUN ? WFS_SUN : d.kind == WX_PARTLY ? WFS_PARTLY : d.kind == WX_CLOUD ? WFS_CLOUD : WFS_RAIN;
}
static inline uint32_t wf_bat_col(uint32_t own) {  // charging — green, low — red
  return wf_now.chg ? WF_GREEN : wf_now.pct >= 0 && wf_now.pct < 20 ? WF_RED : own;
}

struct GfList;  // (wfglyph.h: up to a thousand dots and strips)
struct WfRun {
  uint8_t part, n;
  bool vis, sig_ok;
  uint32_t sig;  // what the last layout was made of (wf_sig): the same — nothing to lay out again (9 Dec 2026)
  char a[16], b[48], c[8];  // (b: Russian — two bytes a letter)
  HaloItem *it;  // n of them, after the struct
  // (wfglyph.h: its list, after the items; the middles of its own fonts; a date out from under the minute hand, and when
  // it went)
  GfList *g;
  float mid, mid2;
  bool aside;
  uint32_t gone;
};
#if WF_GLYPHS
#include "wfglyph.h"
#endif

static void wf_layer_free(FaceRun &R) {
  WfRun *P = R.wf;
  if (!P) return;
  for (int j = 0; j < P->n; j++) P->it[j].~HaloItem();
  free(P);
  R.wf = nullptr;
}
static void wf_layer_build(const FaceScreen &S, int i) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  const int part = L.p2 < 0 ? 0 : L.p2 > WF_PARTS - 1 ? WF_PARTS - 1 : (int)(L.p2 + 0.5f);
#if WF_GLYPHS
  const int items = gf_has(part) ? gf_spec(part).items : WF_ITEMS[part];
  const size_t size = sizeof(WfRun) + items * sizeof(HaloItem) + gf_room_of(part);
#else
  if (part >= WF_DOTTIME || part == WF_DTGLYPH) return;  // (not in this firmware)
  const int items = WF_ITEMS[part];
  const size_t size = sizeof(WfRun) + items * sizeof(HaloItem);
#endif
#if !WF_LETTERS
  if (!gf_has(part)) return;
#endif
#ifdef __EMSCRIPTEN__
  void *m = calloc(1, size);
#else
  void *m = heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM);
  if (!m) m = calloc(1, size);
#endif
  if (!m) return;
  WfRun &P = *(R.wf = (WfRun *)m);
  P.part = part, P.n = items, P.it = (HaloItem *)(&P + 1);
  for (int j = 0; j < P.n; j++) new (&P.it[j]) HaloItem();
#if WF_GLYPHS
  if (gf_has(part)) gf_build(L, P, P.it + items);
#endif
#if WF_LETTERS
  if (!wf_mids) {
    wf_mids = true;
    for (int f = 0; f < WFF_N; f++) wf_mid[f] = halo_text_mid(*WF_FONT[f], WF_DIGITS[f] ? "0258" : "ABEFHKMNT0258");
    wf_ic_mid[0] = halo_text_mid(gl_wf_ic34, WF_SKY_IC[WFS_CLOUD]) , wf_ic_mid[1] = halo_text_mid(gl_wf_ic46, WF_SKY_IC[WFS_CLOUD]);
  }
#endif
}

#if WF_LETTERS
// ---------- Items (through the view) ----------
static void wf_rect(HaloItem &it, float x0, float y0, float x1, float y1, float r, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_RRECT, it.x = (x0 + x1) * 0.5f, it.y = (y0 + y1) * 0.5f, it.w = x1 - x0, it.h = y1 - y0, it.r = r;
  it.scale = 1, it.color = wf_tint(col), it.alpha = x1 > x0 && y1 > y0 ? a : 0, it.on_black = true, it.on = nullptr;
  halo_view_commit(it, v);
}
// a line of text, its left edge at x, its middle at y; returns its width
static float wf_text(HaloItem &it, int f, const char *s, float x, float y, float sc, uint32_t col, float a, const HaloView &v,
                     int sp = 0) {
  wx_text(it, *WF_FONT[f], s, wf_mid[f], 0, x, y, sc, wf_tint(col), a, nullptr, sp);
  halo_view_commit(it, v);
  return halo_text_width(*WF_FONT[f], s, sp) * sc;
}
static inline float wf_width(int f, const char *s, float sc, int sp = 0) { return halo_text_width(*WF_FONT[f], s, sp) * sc; }
static float wf_icon(HaloItem &it, bool big, float x, float y, float sc, uint32_t col, float a, const HaloView &v) {
  const HaloFont &f = big ? gl_wf_ic46 : gl_wf_ic34;
  wx_text(it, f, WF_SKY_IC[wf_now.sky], wf_ic_mid[big], 0, x, y, sc, wf_tint(col), a, nullptr);
  halo_view_commit(it, v);
  return halo_text_width(f, WF_SKY_IC[wf_now.sky]) * sc;
}
static void wf_dot(HaloItem &it, float x, float y, float r, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_CIRCLE, it.x = x, it.y = y, it.r = r, it.scale = 1, it.color = wf_tint(col), it.alpha = a, it.on_black = true;
  it.on = nullptr;
  halo_view_commit(it, v);
}
// (a text over a colored plaque: blended, not dimmed to black)
static float wf_text_on(HaloItem &it, int f, const char *s, float x, float y, float sc, uint32_t col, float a,
                        const HaloView &v, int sp = 0) {
  wx_text(it, *WF_FONT[f], s, wf_mid[f], 0, x, y, sc, wf_tint(col), a, nullptr, sp);
  it.on_black = false;
  halo_view_commit(it, v);
  return halo_text_width(*WF_FONT[f], s, sp) * sc;
}
// A plaque with one cut corner, of 6 strips: cut > 0 — its right side leans in to the bottom, cut < 0 — its left side
// leans in to the top
static void wf_plaque(WfRun &P, int &n, float x0, float y0, float x1, float y1, float cut, uint32_t col, float a,
                      const HaloView &v) {
  for (int k = 0; k < 6; k++) {
    const float ya = roundf(y0 + (y1 - y0) * k / 6), yb = roundf(y0 + (y1 - y0) * (k + 1) / 6), f = (k + 0.5f) / 6;
    if (cut > 0) wf_rect(P.it[n++], x0, ya, roundf(x1 - cut * f), yb, 0, col, a, v);
    else wf_rect(P.it[n++], roundf(x0 - cut * (1 - f)), ya, x1, yb, 0, col, a, v);
  }
}
static bool wf_round;  // (wf_px draws round dots: the dot matrix)
// Squares: a glyph's rows from (x, y) — its top left; returns how many cells wide it is
static int wf_px(WfRun &P, int &n, const char *const *rows, int count, float x, float y, float cell, float gap, uint32_t col,
                 float a, const HaloView &v) {
  int w = 0;
  for (int r = 0; r < count && rows[r]; r++) {
    const char *row = rows[r];
    int c = 0;
    for (; row[c]; c++) {
      if (row[c] != '#' || n >= P.n) continue;
      if (wf_round) wf_dot(P.it[n++], x + c * cell + (cell - gap) / 2, y + r * cell + (cell - gap) / 2, (cell - gap) / 2, col, a, v);
      else wf_rect(P.it[n++], x + c * cell, y + r * cell, x + (c + 1) * cell - gap, y + (r + 1) * cell - gap, 0, col, a, v);
    }
    if (c > w) w = c;
  }
  return w;
}
static const char *const *wf_px_glyph(const char *&s) {  // the glyph at s (moved past it); nullptr — none of ours
  const unsigned char c = (unsigned char)*s;
  if (c >= '0' && c <= '9') return s++, WF_PX_DIGIT[c - '0'];
  if (c == ':') return s++, WF_PX_COLON;
  if (c == '-') return s++, WF_PX_MINUS;
  if (c == 0xC2 && (unsigned char)s[1] == 0xB0) return s += 2, WF_PX_DEG;
  return s++, nullptr;
}
static int wf_px_cells(const char *s) {  // a string's width in cells (a cell between its glyphs)
  int w = 0;
  while (*s) {
    const char *const *g = wf_px_glyph(s);
    if (g) w += (int)strlen(g[0]) + 1;
  }
  return w > 0 ? w - 1 : 0;
}
static void wf_px_str(WfRun &P, int &n, const char *s, float x, float y, float cell, float gap, uint32_t col, float a,
                      const HaloView &v) {
  while (*s) {
    const char *const *g = wf_px_glyph(s);
    if (g) x += (wf_px(P, n, g, 7, x, y, cell, gap, col, a, v) + 1) * cell;
  }
}
// The frame: a rounded rectangle's line from its top left corner's end clockwise — 8 pieces (a side, a corner, …), the
// part 0..1 of its length
static void wf_frame(WfRun &P, int &n, float x0, float y0, float x1, float y1, float r, float w, float part, uint32_t col,
                     float a, const HaloView &v) {
  const float lh = x1 - x0 - 2 * r, lv = y1 - y0 - 2 * r, la = r * (HALO_PI / 2), total = 2 * (lh + lv) + 4 * la;
  float left = part * total;
  const float cxs[4] = {x1 - r, x1 - r, x0 + r, x0 + r}, cys[4] = {y0 + r, y1 - r, y1 - r, y0 + r};
  for (int k = 0; k < 4; k++) {
    const float len = k & 1 ? lv : lh, f = left >= len ? 1 : left <= 0 ? 0 : left / len, d = len * f, h = w / 2;
    HaloItem &side = P.it[n++];
    if (k == 0) wf_rect(side, x0 + r, y0 - h, x0 + r + d, y0 + h, 0, col, a, v);
    else if (k == 1) wf_rect(side, x1 - h, y0 + r, x1 + h, y0 + r + d, 0, col, a, v);
    else if (k == 2) wf_rect(side, x1 - r - d, y1 - h, x1 - r, y1 + h, 0, col, a, v);
    else wf_rect(side, x0 - h, y1 - r - d, x0 + h, y1 - r, 0, col, a, v);
    left -= len;
    const float fa = left >= la ? 1 : left <= 0 ? 0 : left / la;
    HaloItem &arc = P.it[n++];
    arc.kind = HI_ARC, arc.x = cxs[k], arc.y = cys[k], arc.r = r, arc.w = w, arc.a0 = k * (HALO_PI / 2);
    arc.a1 = arc.a0 + fa * (HALO_PI / 2), arc.scale = 1, arc.color = wf_tint(col), arc.alpha = fa > 0.002f ? a : 0;
    arc.on_black = true, arc.on = nullptr;
    halo_view_commit(arc, v);
    left -= la;
  }
}

// What a part's own motion shows at ms: a step number, the same as long as the part looks the same (the blinks, the
// breathing strip, the jumps, the flicker below) — so a still part is laid out only when its numbers change
static uint32_t wf_tick(int part, uint32_t ms) {
  switch (part) {
    case WF_CYCLOCK: { const uint32_t ph = ms % 5000; return ph < 4600 ? 0 : 1 + ((ph - 4600) / 134 > 2 ? 2 : (ph - 4600) / 134); }
    case WF_CYDECO: case WF_TMCLOCK: return (ms / 500) & 1;
    case WF_NNCLOCK: { const uint32_t ph = ms % 6000; return ph >= 180 && ph < 300 ? 1 : ph >= 480 && ph < 600 ? 2 : ph >= 3120 && ph < 3240 ? 3 : 0; }
    default: return 0;
  }
}
// Everything a layout reads, hashed (FNV-1a): the place, the view, the inks, the minute, the battery, the weather,
// the dock's tint, the motion's step
static uint32_t wf_sig(const FaceLayer &L, int part, float a, const HaloView &v, uint32_t tick) {
  struct {
    float dx, dy, k, a, vx, vy, vs, dock;
    uint32_t c1, c2, c3, dcol, tick;
    int16_t min, hour, mday, mon, wday, year;
    int8_t pct, part;
    uint8_t chg, sky, over, calm, ru;
    char deg[8];
  } k;
  memset(&k, 0, sizeof k);  // (the padding too)
  k.dx = L.dx, k.dy = L.dy, k.k = L.k, k.a = a, k.vx = v.x, k.vy = v.y, k.vs = v.s, k.dock = dock_k;
  k.c1 = L.color, k.c2 = L.color2, k.c3 = L.color3, k.dcol = dock_col, k.tick = tick;
  k.ru = lang_ru(FL_WFACE);  // (the words' language: the editor's page may change it)
  k.min = wf_now.t.tm_min, k.hour = fc_shown_hour(wf_now.t.tm_hour), k.mday = wf_now.t.tm_mday, k.mon = wf_now.t.tm_mon;
  k.wday = wf_now.t.tm_wday, k.year = wf_now.t.tm_year, k.pct = wf_now.pct, k.part = part;
  k.chg = wf_now.chg, k.sky = wf_now.sky, k.over = v.over, k.calm = fc_calm;
  memcpy(k.deg, wf_now.deg, sizeof k.deg);
  uint32_t h = 2166136261u;
  const uint8_t *b = (const uint8_t *)&k;
  for (size_t i = 0; i < sizeof k; i++) h = (h ^ b[i]) * 16777619u;
  return h;
}
#endif

static void wf_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
#if WF_GLYPHS
  if (S.run[i].wf && gf_has(S.run[i].wf->part)) return gf_layout(S, i, a, v);
#endif
#if WF_LETTERS
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  WfRun *Pp = R.wf;
  if (Pp) {  // (nothing changed since the last layout: its items and its box stand)
    wf_read();
    const uint32_t sig = wf_sig(L, Pp->part, a * v.a, v, wf_tick(Pp->part, fc_calm ? 0 : halo_ms()));
    if (Pp->sig_ok && Pp->sig == sig) return;
    Pp->sig = sig, Pp->sig_ok = true;
  }
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  const float ax = CX + L.dx, ay = CY + L.dy, s = L.k > 0.05f ? L.k : 1;
  R.ax = ax, R.ay = ay;
  if (!Pp) return;
  WfRun &P = *Pp;
  a *= v.a;
  if (a <= 0.004f) {
    if (P.vis) {
      for (int j = 0; j < P.n; j++)
        if (P.it[j].shown || P.it[j].alpha > 0) P.it[j].alpha = 0, halo_view_commit(P.it[j], v);
      P.vis = false;
    }
    return;
  }
  P.vis = true;
  wf_read();
  const WfNow &N = wf_now;
  const uint32_t ink = L.color, dim = L.color2, acc = L.color3;
  int n = 0;
  if (N.pct < 0) snprintf(P.a, sizeof P.a, "--%%");
  else snprintf(P.a, sizeof P.a, "%d%%", N.pct);
  const float pc = N.pct < 0 ? 0 : N.pct * 0.01f;
  const uint32_t ms = fc_calm ? 0 : halo_ms();  // (what moves: its clock; Always On — still, everything lit)
  switch (P.part) {
    case WF_WXROW: {  // icon 34, 12, degrees, 12, the word
      const float wi = halo_text_width(gl_wf_ic34, WF_SKY_IC[N.sky]) * s, wt = wf_width(WFF_T27, N.deg, s);
      const float ww = wf_width(WFF_T27, wf_sky_word(N.sky), s);
      float x = ax - (wi + wt + ww + 24 * s) / 2;
      x += wf_icon(P.it[n++], false, x, ay, s, ink, a, v) + 12 * s;
      x += wf_text(P.it[n++], WFF_T27, N.deg, x, ay, s, ink, a, v) + 12 * s;
      wf_text(P.it[n++], WFF_T27, wf_sky_word(N.sky), x, ay, s, dim, a, v);
      break;
    }
    case WF_BATPILL: {  // the pill 46 × 22 (a 2 px line), its nub, 11, "86%"
      const float wt = wf_width(WFF_T27, P.a, s), x = ax - (52 * s + 11 * s + wt) / 2, y = ay - 11 * s;
      wf_rect(P.it[n++], x, y, x + 46 * s, y + 22 * s, 8 * s, ink, a, v);
      wf_rect(P.it[n++], x + 2 * s, y + 2 * s, x + 44 * s, y + 20 * s, 6 * s, 0x000000, a, v);
      wf_rect(P.it[n++], x + 4 * s, y + 4 * s, x + (4 + 38 * pc) * s, y + 18 * s, 3 * s, wf_bat_col(ink), a, v);
      wf_rect(P.it[n++], x + 47 * s, y + 7 * s, x + 50 * s, y + 15 * s, 1.5f * s, ink, a, v);
      wf_text(P.it[n++], WFF_T27, P.a, x + 63 * s, ay, s, ink, a, v);
      break;
    }
    case WF_WXSTACK: {  // icon 46, 10, big degrees; the word under them — from the left edge
      const float x = ax - 70 * s;
      const float wi = wf_icon(P.it[n++], true, x, ay - 16 * s, s, ink, a, v);
      wf_text(P.it[n++], WFF_N50, N.deg, x + wi + 10 * s, ay - 16 * s, s, ink, a, v);
      wf_text(P.it[n++], WFF_T22, wf_sky_word(N.sky), x, ay + 28 * s, s, dim, a, v);
      break;
    }
    case WF_DATESTACK: {  // "28 Aug", the day under it
      if (lang_ru(FL_WFACE)) snprintf(P.b, sizeof P.b, "%d %s", N.t.tm_mday, RU_MON3[N.t.tm_mon % 12]), lang_lower(P.b);  // «28 авг»
      else snprintf(P.b, sizeof P.b, "%d %.3s", N.t.tm_mday, WF_MON[N.t.tm_mon % 12]);
      wf_text(P.it[n++], WFF_B34, P.b, ax - 70 * s, ay - 13 * s, s, ink, a, v);
      wf_text(P.it[n++], WFF_T22, wf_dow(N.t.tm_wday % 7), ax - 70 * s, ay + 22 * s, s, dim, a, v);
      break;
    }
    case WF_PXCLOCK: {  // cells of 16 with a 3 px gap
      snprintf(P.b, sizeof P.b, "%02d:%02d", fc_shown_hour(N.t.tm_hour), N.t.tm_min);
      const float cell = 16 * s, gap = 3 * s, w = wf_px_cells(P.b) * cell - gap, h = 7 * cell - gap;
      wf_px_str(P, n, P.b, ax - w / 2, ay - h / 2, cell, gap, ink, a, v);
      break;
    }
    case WF_PXDATE: {
      snprintf(P.b, sizeof P.b, "%s %02d.%02d", wf_dow3(N.t.tm_wday % 7), N.t.tm_mday, N.t.tm_mon + 1);
      wf_text(P.it[n++], WFF_M23, P.b, ax - wf_width(WFF_M23, P.b, s, 1) / 2, ay, s, ink, a, v, 1);
      break;
    }
    case WF_PXBAT: {  // ten cells 9 × 18, 3 between; 12; "86%"
      const float wt = wf_width(WFF_M23, P.a, s, 1), x = ax - (117 * s + 12 * s + wt) / 2;
      const int on = N.pct < 0 ? 0 : (N.pct + 5) / 10;
      for (int k = 0; k < 10; k++)
        wf_rect(P.it[n++], x + k * 12 * s, ay - 9 * s, x + (k * 12 + 9) * s, ay + 9 * s, 0, k < on ? wf_bat_col(acc) : WF_OFF, a, v);
      wf_text(P.it[n++], WFF_M23, P.a, x + 129 * s, ay, s, ink, a, v, 1);
      break;
    }
    case WF_PXWX: {  // the sky in cells of 6 (a 1 px gap), 22, the degrees in the same cells
      const float cell = 6 * s, gap = s;
      int rows = 0, cols = 0;
      for (; WF_PX_SKY[N.sky][rows]; rows++) cols = (int)fmaxf(cols, strlen(WF_PX_SKY[N.sky][rows]));
      const float wi = cols * cell, wt = wf_px_cells(N.deg) * cell, x = ax - (wi + 22 * s + wt) / 2;
      wf_px(P, n, WF_PX_SKY[N.sky], 10, x, ay - rows * cell / 2, cell, gap, acc, a, v);
      wf_px_str(P, n, N.deg, x + wi + 22 * s, ay - 7 * cell / 2, cell, gap, ink, a, v);
      break;
    }
    case WF_DATELINE: {  // "Friday" bold, 8, "28 August" dim
      if (lang_ru(FL_WFACE)) snprintf(P.b, sizeof P.b, "%d %s", N.t.tm_mday, RU_MON_DATE[N.t.tm_mon % 12]), lang_lower(P.b);  // «28 августа»
      else snprintf(P.b, sizeof P.b, "%d %s", N.t.tm_mday, WF_MON[N.t.tm_mon % 12]);
      const float wd = wf_width(WFF_B26, wf_dow(N.t.tm_wday % 7), s), wm = wf_width(WFF_T27, P.b, s * 0.963f);
      const float x = ax - (wd + 8 * s + wm) / 2;
      wf_text(P.it[n++], WFF_B26, wf_dow(N.t.tm_wday % 7), x, ay, s, ink, a, v);
      wf_text(P.it[n++], WFF_T27, P.b, x + wd + 8 * s, ay, s * 0.963f, dim, a, v);
      break;
    }
    case WF_FRAME: {  // 9 px inside the glass: its track, the battery's part of it over the track
      const float x0 = L.dx + 9, y0 = L.dy + 9, x1 = L.dx + HALO_W - 9, y1 = L.dy + HALO_H - 9, r = fminf(105, fminf(HALO_W, HALO_H) / 2.0f - 10);
      wf_frame(P, n, x0, y0, x1, y1, r, 5 * s, 1, dim, a, v);
      wf_frame(P, n, x0, y0, x1, y1, r, 5 * s, pc, wf_bat_col(acc), a, v);
      break;
    }
    case WF_PCT:
      wf_text(P.it[n++], WFF_N20, P.a, ax - wf_width(WFF_N20, P.a, s, 2) / 2, ay, s, wf_bat_col(acc), a, v, 2);
      break;
    case WF_WCLOCK: {
      snprintf(P.b, sizeof P.b, "%02d:%02d", fc_shown_hour(N.t.tm_hour), N.t.tm_min);
      wf_text(P.it[n++], WFF_W94, P.b, ax - wf_width(WFF_W94, P.b, s) / 2, ay, s, ink, a, v);
      break;
    }
    // ---------- 1 cyberpunk ----------
    case WF_CYCLOCK: {  // the double (color2) 4 px to the right under the digits; every 5 s — three jumps
      snprintf(P.b, sizeof P.b, "%02d:%02d", fc_shown_hour(N.t.tm_hour), N.t.tm_min);
      static const float JUMP[3] = {-14, 12, -6};
      const uint32_t ph = ms % 5000;
      const float j = ph >= 4600 ? JUMP[(ph - 4600) / 134 > 2 ? 2 : (ph - 4600) / 134] * s : 0;
      const float x = ax - wf_width(WFF_CY172, P.b, s, -2) / 2;
      wf_text(P.it[n++], WFF_CY172, P.b, x + 4 * s - j * 0.5f, ay, s, dim, a, v, -2);
      wf_text_on(P.it[n++], WFF_CY172, P.b, x + j, ay, s, ink, a, v, -2);
      break;
    }
    case WF_CYDATE: {  // "FRI // 28.08" in black on a plaque cut at its right
      snprintf(P.b, sizeof P.b, "%s // %02d.%02d", wf_dow3(N.t.tm_wday % 7), N.t.tm_mday, N.t.tm_mon + 1);
      const float tw = wf_width(WFF_CY21, P.b, s, 2), w = tw + 38 * s, x = roundf(ax - w / 2), y = roundf(ay - 17.5f * s);
      wf_plaque(P, n, x, y, x + w, y + 35 * s, 14 * s, ink, a, v);
      wf_text_on(P.it[n++], WFF_CY21, P.b, x + 14 * s, ay, s, 0x000000, a, v, 2);
      break;
    }
    case WF_CYBAT: {  // eight cells 8 × 18, 3 between; 9; "86%"
      const float wt = wf_width(WFF_CY21, P.a, s, 1), x = ax - (85 * s + 9 * s + wt) / 2;
      const int on = N.pct < 0 ? 0 : (N.pct * 8 + 50) / 100;
      for (int k = 0; k < 8; k++)
        wf_rect(P.it[n++], x + k * 11 * s, ay - 9 * s, x + (k * 11 + 8) * s, ay + 9 * s, 0, k < on ? wf_bat_col(ink) : dim, a, v);
      wf_text(P.it[n++], WFF_CY21, P.a, x + 94 * s, ay, s, wf_bat_col(ink), a, v, 1);
      break;
    }
    case WF_CYWX: {  // the sky's icon and "-3° SNOW" in black on a plaque cut at its left
      snprintf(P.b, sizeof P.b, "%s %s", N.deg, wf_sky_caps(N.sky));
      const float is = 0.88f * s, wi = halo_text_width(gl_wf_ic34, WF_SKY_IC[N.sky]) * is, tw = wf_width(WFF_CY25, P.b, s, 1);
      const float w = 20 * s + wi + 8 * s + tw + 16 * s, x = roundf(ax - w / 2), y = roundf(ay - 18.5f * s);
      wf_plaque(P, n, x, y, x + w, y + 37 * s, -14 * s, ink, a, v);
      HaloItem &ic = P.it[n++];
      wx_text(ic, gl_wf_ic34, WF_SKY_IC[N.sky], wf_ic_mid[0], 0, x + 20 * s, ay, is, 0x000000, a, nullptr);
      ic.on_black = false;
      halo_view_commit(ic, v);
      wf_text_on(P.it[n++], WFF_CY25, P.b, x + 20 * s + wi + 8 * s, ay, s, 0x000000, a, v, 1);
      break;
    }
    case WF_CYDECO: {  // "SYS//OK" and a block blinking once a second
      const char *sys = TR(FL_WFACE, "SYS//OK", "СИС//ОК");
      const float tw = wf_width(WFF_M17, sys, s, 1), x = ax - (tw + 8 * s + 9 * s) / 2;
      wf_text(P.it[n++], WFF_M17, sys, x, ay, s, dim, a, v, 1);
      wf_rect(P.it[n++], x + tw + 8 * s, ay - 8 * s, x + tw + 17 * s, ay + 8 * s, 0, ink, (ms / 500) & 1 ? 0 : a, v);
      break;
    }
    // ---------- 2 green terminal ----------
    case WF_TMTABS: {  // CLOCK lit, WX and PWR as frames
      const char *const TAB[3] = {TR(FL_WFACE, "CLOCK", "ЧАСЫ"), TR(FL_WFACE, "WX", "НЕБО"), TR(FL_WFACE, "PWR", "ЗАР")};
      float tw[3], total = 12 * s;
      for (int k = 0; k < 3; k++) tw[k] = wf_width(WFF_M19, TAB[k], s, 1), total += tw[k] + 24 * s;
      float x = roundf(ax - total / 2);
      const float y0 = roundf(ay - 15.5f * s), y1 = y0 + roundf(31 * s);
      for (int k = 0; k < 3; k++) {
        const float w = roundf(tw[k] + 24 * s);
        if (k == 0) {
          wf_rect(P.it[n++], x, y0, x + w, y1, 0, ink, a, v);
          wf_text_on(P.it[n++], WFF_M19, TAB[k], x + 12 * s, ay, s, 0x000000, a, v, 1);
        } else {
          wf_rect(P.it[n++], x, y0, x + w, y1, 0, 0x0F5A2A, a, v);
          wf_rect(P.it[n++], x + 2 * s, y0 + 2 * s, x + w - 2 * s, y1 - 2 * s, 0, 0x000000, a, v);
          wf_text(P.it[n++], WFF_M19, TAB[k], x + 12 * s, ay, s, dim, a, v, 1);
        }
        x += w + 6 * s;
      }
      break;
    }
    case WF_TMCLOCK: {  // the time and a cursor 30 × 88 after it, blinking once a second
      snprintf(P.b, sizeof P.b, "%02d:%02d", fc_shown_hour(N.t.tm_hour), N.t.tm_min);
      const float tw = wf_width(WFF_M122, P.b, s, -5), x = ax - (tw + 46 * s) / 2;
      wf_text(P.it[n++], WFF_M122, P.b, x, ay, s, ink, a, v, -5);
      wf_rect(P.it[n++], x + tw + 16 * s, ay - 44 * s, x + tw + 46 * s, ay + 44 * s, 0, ink, (ms / 500) & 1 ? 0 : a, v);
      break;
    }
    case WF_TMDATE: {  // "DATE" dim, "FRI 28 AUG" — a column of 84 for the label
      snprintf(P.b, sizeof P.b, "%s %02d %s", wf_dow3(N.t.tm_wday % 7), N.t.tm_mday, wf_mon3(N.t.tm_mon % 12));
      const float x = ax - 110 * s;
      wf_text(P.it[n++], WFF_M23, TR(FL_WFACE, "DATE", "ДАТА"), x, ay, s, dim, a, v);
      wf_text(P.it[n++], WFF_M23, P.b, x + 84 * s, ay, s, ink, a, v);
      break;
    }
    case WF_TMWX: {  // "WX" dim, the icon, "SNOW -3°"
      snprintf(P.b, sizeof P.b, "%s %s", wf_sky_caps(N.sky), N.deg);
      const float x = ax - 110 * s, is = 0.82f * s;
      wf_text(P.it[n++], WFF_M23, TR(FL_WFACE, "WX", "НЕБО"), x, ay, s, dim, a, v);
      HaloItem &ic = P.it[n++];
      wx_text(ic, gl_wf_ic34, WF_SKY_IC[N.sky], wf_ic_mid[0], 0, x + 84 * s, ay, is, wf_tint(ink), a, nullptr);
      halo_view_commit(ic, v);
      wf_text(P.it[n++], WFF_M23, P.b, x + 84 * s + halo_text_width(gl_wf_ic34, WF_SKY_IC[N.sky]) * is + 10 * s, ay, s, ink, a, v);
      break;
    }
    case WF_TMPWR: {  // "PWR" dim, ten cells 8 × 18, "86%"
      const float x = ax - 110 * s;
      const int on = N.pct < 0 ? 0 : (N.pct + 5) / 10;
      wf_text(P.it[n++], WFF_M23, TR(FL_WFACE, "PWR", "ЗАР"), x, ay, s, dim, a, v);
      for (int k = 0; k < 10; k++)
        wf_rect(P.it[n++], x + (84 + k * 11) * s, ay - 9 * s, x + (92 + k * 11) * s, ay + 9 * s, 0, k < on ? wf_bat_col(ink) : 0x0F4A24, a, v);
      wf_text(P.it[n++], WFF_M23, P.a, x + 201 * s, ay, s, ink, a, v);
      break;
    }
    // ---------- 3 dots and glyphs ----------
    case WF_DTCLOCK: {  // round dots: cells of 15, 3 between
      snprintf(P.b, sizeof P.b, "%02d:%02d", fc_shown_hour(N.t.tm_hour), N.t.tm_min);
      const float cell = 15 * s, gap = 3 * s, w = wf_px_cells(P.b) * cell - gap, h = 7 * cell - gap;
      wf_round = true;
      wf_px_str(P, n, P.b, ax - w / 2, ay - h / 2, cell, gap, ink, a, v);
      wf_round = false;
      break;
    }
    case WF_DTDATE: {
      snprintf(P.b, sizeof P.b, "%s %02d %s", wf_dow3(N.t.tm_wday % 7), N.t.tm_mday, wf_mon3(N.t.tm_mon % 12));
      wf_text(P.it[n++], WFF_M21, P.b, ax - wf_width(WFF_M21, P.b, s, 3) / 2, ay, s, ink, a, v, 3);
      break;
    }
    case WF_DTPCT:
      wf_text(P.it[n++], WFF_M21, P.a, ax - wf_width(WFF_M21, P.a, s, 3) / 2, ay, s, ink, a, v, 3);
      break;
    case WF_DTWX: {  // the sky's icon, 16, the degrees in round dots (cells of 6, 1.5 between)
      const float cell = 6 * s, gap = 1.5f * s, wi = halo_text_width(gl_wf_ic34, WF_SKY_IC[N.sky]) * s;
      const float wt = wf_px_cells(N.deg) * cell - gap, x = ax - (wi + 16 * s + wt) / 2;
      wf_icon(P.it[n++], false, x, ay, s, ink, a, v);
      wf_round = true;
      wf_px_str(P, n, N.deg, x + wi + 16 * s, ay - (7 * cell - gap) / 2, cell, gap, ink, a, v);
      wf_round = false;
      break;
    }
    case WF_DTWORD:
      wf_text(P.it[n++], WFF_M21, wf_sky_caps(N.sky), ax - wf_width(WFF_M21, wf_sky_caps(N.sky), s, 3) / 2, ay, s, dim, a, v, 3);
      break;
    // ---------- 4 neon sign ----------
    case WF_NNCLOCK: {  // the last digit an item of its own: it flickers (6 s: three short dips)
      snprintf(P.b, sizeof P.b, "%02d:%d", fc_shown_hour(N.t.tm_hour), N.t.tm_min / 10);
      snprintf(P.c, sizeof P.c, "%d", N.t.tm_min % 10);
      const uint32_t ph = ms % 6000;
      const float fl = (ph >= 180 && ph < 300) ? 0.3f : (ph >= 480 && ph < 600) ? 0.45f : (ph >= 3120 && ph < 3240) ? 0.4f : 1;
      const float w1 = wf_width(WFF_NN146, P.b, s, 2) + 2 * s, w2 = wf_width(WFF_NN146, P.c, s, 2), x = ax - (w1 + w2) / 2;
      wf_text(P.it[n++], WFF_NN146, P.b, x, ay, s, ink, a, v, 2);
      wf_text(P.it[n++], WFF_NN146, P.c, x + w1, ay, s, ink, a * fl, v, 2);
      break;
    }
    case WF_NNDATE: {  // "FRI · 28 AUG"
      snprintf(P.b, sizeof P.b, "%s \xC2\xB7 %d %s", wf_dow3(N.t.tm_wday % 7), N.t.tm_mday, wf_mon3(N.t.tm_mon % 12));
      wf_text(P.it[n++], WFF_NN30, P.b, ax - wf_width(WFF_NN30, P.b, s, 6) / 2, ay, s, ink, a, v, 6);
      break;
    }
    case WF_NNWX: {  // the sky's icon 40, 8, tube degrees
      const float is = 0.87f * s, wi = halo_text_width(gl_wf_ic46, WF_SKY_IC[N.sky]) * is, wt = wf_width(WFF_NN34, N.deg, s);
      const float x = ax - (wi + 8 * s + wt) / 2;
      wf_icon(P.it[n++], true, x, ay, is, ink, a, v);
      wf_text(P.it[n++], WFF_NN34, N.deg, x + wi + 8 * s, ay, s, ink, a, v);
      break;
    }
    default: {  // WF_NNBAT: the pill 46 × 22, 11, tube "86%"
      const float wt = wf_width(WFF_NN34, P.a, s), x = ax - (52 * s + 11 * s + wt) / 2, y = ay - 11 * s;
      wf_rect(P.it[n++], x, y, x + 46 * s, y + 22 * s, 8 * s, ink, a, v);
      wf_rect(P.it[n++], x + 2 * s, y + 2 * s, x + 44 * s, y + 20 * s, 6 * s, 0x000000, a, v);
      wf_rect(P.it[n++], x + 4 * s, y + 4 * s, x + (4 + 38 * pc) * s, y + 18 * s, 3 * s, wf_bat_col(ink), a, v);
      wf_rect(P.it[n++], x + 47 * s, y + 7 * s, x + 50 * s, y + 15 * s, 1.5f * s, ink, a, v);
      wf_text(P.it[n++], WFF_NN34, P.a, x + 63 * s, ay, s, wf_bat_col(ink), a, v);
      break;
    }
  }
  for (int j = n; j < P.n; j++)
    if (P.it[j].shown || P.it[j].alpha > 0) P.it[j].alpha = 0, halo_view_commit(P.it[j], v);
  for (int j = 0; j < n; j++) box_add(R.box, P.it[j]);
#endif
}

static void wf_draw(const FaceScreen &S, int i) {
  const WfRun *P = S.run[i].wf;
  if (!P || !P->vis) return;
#if WF_GLYPHS
  if (gf_has(P->part)) return gf_draw_part(*P);
#endif
  for (int j = 0; j < P->n; j++) halo_item_draw(P->it[j]);
}
