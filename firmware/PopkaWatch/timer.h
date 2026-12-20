// timer.h — Timer (FL_TIMER), the 2.06's (12 Dec 2026; the user's picks: layout 2 "tiles" of
// web/mockups/watch206-timer10.html, Always On variant 3 "the ring along the glass" of watch206-timer-aod.html).
//
// Redone 12 Dec 2026 (watch206-timer-redo15.html, the user's picks): Time's up = 1 "ripples" (black, no full-screen
// orange), the new timer = 4 "the kitchen dial", Always On while it runs = 1 "the minutes over the whole screen" (its
// own screen instead of the face).
// The list: the saved timers as tiles 3 × 2 (held upright 2 × 3), the last cell "+"; a tap starts one, a long press
// — edit: the tiles wiggle, each with a red ×, Done (or a tap past them) — out. "+" — a new one on the kitchen dial:
// the finger winds round the ring (a turn = 60 min, a second turn — an inner ring, up to 2 h), the motor ticks every
// minute (the ratchet); Start — it runs at once and is kept as a tile (if not one yet and there is room), × — back.
// Running — the same dial (run10, take 1): its ring is what is left, the time in it; Pause / Play, +1 min, Stop as
// big plates where Start and × were. One timer at a time; up to TM_MAX tiles.
// The end (the agreed logic, watch206-timer-aod.html): the end is kept as the wall clock's (time_t) in flash too — a
// restart goes on with it; asleep, the watch wakes for it by settings_wake_ms / settings_due (Pomodoro's door, power.h:
// no change to the sleep itself — one wake-up at the end). Then over everything, on black: orange rings spread from
// the middle, the length, the time past the end (+0:07), +1 min / Stop along the glass; the motor's pattern again and
// again, stronger each time (TM_RING_S at most); nobody pressed — "Timer ended", Restart / OK; the watch then goes to
// Always On as usual, a small "ended 08:33" over the face until it is woken.
// Always On while a timer runs (timer_over_*, from PopkaWatch.ino over everything, along power.h's view): its own
// screen over the face — the time and the date at the top, the minutes left big (Always On's one frame a minute;
// the last one "<1"), "ends 08:33" at the bottom. No wake-ups of its own.
// The studio (12 Dec 2026, the user's word: "full control of every element of every screen"): the screens are the
// editor's pages (TV_*: Timers, Edit, New timer, Running, Paused, Time's up, Timer ended, Always On — Edit pins each
// copy of the engine to one, timer_pin_page; Try's switch brings the watch there, timer show N), every element is a
// layer of its own (FL_TPART, TPT_*: place, size, width and height, inner and outer corners, colours; this file draws
// them, tm_part). Handbook: docs/popkawatch-timer.md.
// Commands: timer — the state; timer start S (seconds); timer end — the running one ends now; timer add S; timer del N
// (the N-th tile); timer stop; timer show N — the studio's page N, as a finger would bring it there.
// Included from settings.h.

#define TM_MAX 5        // saved timers (the sixth cell is "+")
#define TM_RING_S 60    // Time's up rings at most this long, then "Timer ended"
#define TM_ACC 0xFF9F43 // the app's colour (the mockups' orange)
#define TM_TEXT 0xFFF8EE
#define TM_DIM 0x9A9A9F
#define TM_TILE 0x17171A
#define TM_GREY 0x232327
#define TM_TRACK 0x222225
#define TM_RED 0xFF5A4E

extern const HaloFont gl_tm_n180, gl_tm_t30, gl_tm_n64, gl_tm_n120, gl_tm_t24, gl_tm_t18, gl_tm_ic30, gl_tm_ic44;
static const char TM_IC_PLUS[] = "\xEF\x81\xA7", TM_IC_PLAY[] = "\xEF\x81\x8B", TM_IC_PAUSE[] = "\xEF\x81\x8C";
static const char TM_IC_STOP[] = "\xEF\x81\x8D", TM_IC_CHECK[] = "\xEF\x80\x8C", TM_IC_X[] = "\xEF\x80\x8D";
static const char TM_IC_HG[] = "\xEF\x89\x92";  // hourglass-half

// The time-up pattern (the port's vib p ringA: tap-tap-tap and a pause) — ms on, off, on…
static const uint16_t TM_PAT[] = {90, 140, 90, 140, 90};
#define TM_PAT_MS (90 * 3 + 140 * 2)
#define TM_PAT_GAP 900

// ---------- The state ----------
static uint32_t tm_tiles[TM_MAX];  // seconds
static int tm_ntiles;
static bool tm_on, tm_paused;      // a timer runs (or is paused)
static int64_t tm_end_us;          // running: when it ends (esp_timer: it goes on in light sleep)
static int64_t tm_left_ms;         // paused: what is left
static uint32_t tm_dur_s;          // its length
static time_t tm_end_t;            // its end, the wall clock's (Always On's "08:33", a restart)
static uint8_t tm_ring;            // 0 — nothing, 1 — Time's up ringing, 2 — Timer ended (waits for OK)
static bool tm_missed;             // ended unanswered: Always On shows "ended 08:33" till the watch wakes
static uint32_t tm_ring_ms, tm_next_ms;
static int tm_cycle;
static Preferences tm_prefs;

static int8_t tm_pin = -1;          // the studio's page shown still (TV_*; -1 — the watch itself: timer_pin_page)
#define TM_DEMO_LEFT_MS 506000      // (the studio's still pages: 08:26 left of 20:00 — no digit 1, the studio's rule)
#define TM_DEMO_DUR_S 1200
static int64_t tm_now_us() { return esp_timer_get_time(); }
static int tm_floor(float x) { const int i = (int)x; return x < i ? i - 1 : i; }  // (no floorf / roundf: rule 15)
static int tm_round(float x) { return tm_floor(x + 0.5f); }
static int64_t tm_left() {  // ms left
  if (tm_pin >= 0) return TM_DEMO_LEFT_MS;
  if (!tm_on) return 0;
  return tm_paused ? tm_left_ms : max((int64_t)0, (tm_end_us - tm_now_us() + 999) / 1000);
}
static bool tm_clock_ok() { return time(nullptr) > 1700000000; }

static void tm_save_tiles() {
  tm_prefs.putBytes("tiles", tm_tiles, sizeof(uint32_t) * tm_ntiles);
  tm_prefs.putUChar("n", (uint8_t)tm_ntiles);
}
static void tm_save_run() {  // (only on start, pause, stop: flash is not written while it runs)
  tm_prefs.putUInt("end", tm_on && !tm_paused && tm_clock_ok() ? (uint32_t)tm_end_t : 0);
  tm_prefs.putUInt("dur", tm_dur_s);
  tm_prefs.putUInt("left", tm_on && tm_paused ? (uint32_t)tm_left_ms : 0);
}
static void tm_load() {
  tm_prefs.begin("timer", false);
  tm_ntiles = tm_prefs.getUChar("n", 255);
  if (tm_ntiles == 255) {  // the first start: a few to begin with
    static const uint32_t DEF[] = {3 * 60, 5 * 60, 20 * 60, 45 * 60};  // (the sixth cell stays "+" with one free)
    tm_ntiles = 4, memcpy(tm_tiles, DEF, sizeof DEF), tm_save_tiles();
  } else {
    tm_ntiles = min(tm_ntiles, TM_MAX);
    tm_prefs.getBytes("tiles", tm_tiles, sizeof(uint32_t) * tm_ntiles);
  }
  tm_dur_s = tm_prefs.getUInt("dur", 0);
  const uint32_t end = tm_prefs.getUInt("end", 0), left = tm_prefs.getUInt("left", 0);
  const time_t now = time(nullptr);
  if (end && tm_clock_ok() && (time_t)end > now) {  // a restart while it ran: on it goes
    tm_on = true, tm_paused = false, tm_end_t = end, tm_end_us = tm_now_us() + (int64_t)(end - now) * 1000000;
    LOG("timer: goes on after the restart — %d s left\n", (int)(end - now));
  } else if (left) {
    tm_on = tm_paused = true, tm_left_ms = left;
  } else if (end) {
    tm_save_run();  // (it ended while the watch was off: forgotten)
  }
}

static void tm_start(uint32_t s) {
  if (!s) return;
  tm_ring = 0, tm_missed = false, halo_vibe_stop();
  tm_on = true, tm_paused = false, tm_dur_s = s;
  tm_end_us = tm_now_us() + (int64_t)s * 1000000, tm_end_t = time(nullptr) + s;
  tm_save_run();
  LOG("timer: %u s started\n", (unsigned)s);
}
static void tm_pause(bool p) {
  if (!tm_on || tm_paused == p) return;
  if (p) tm_left_ms = tm_left(), tm_paused = true;
  else tm_paused = false, tm_end_us = tm_now_us() + tm_left_ms * 1000, tm_end_t = time(nullptr) + (tm_left_ms + 999) / 1000;
  tm_save_run();
}
static void tm_stop() {
  tm_on = tm_paused = false;
  tm_save_run();
}
static void tm_add_min() {  // +1 min: running — onto it; ringing — a new minute
  if (tm_ring) return tm_start(60);
  if (!tm_on) return;
  if (tm_paused) tm_left_ms += 60000;
  else tm_end_us += 60000000, tm_end_t += 60;
  tm_dur_s += 60;
  tm_save_run();
}

static bool tm_due() { return tm_on && !tm_paused && tm_now_us() >= tm_end_us; }  // (power.h: before the frame's tick)
static uint32_t tm_wake_ms() {  // power.h: wake the board then (0 — no need)
  if (!tm_on || tm_paused) return 0;
  const int64_t ms = (tm_end_us - tm_now_us()) / 1000 + 20;
  return ms < 1 ? 1 : ms > 0x7FFFFFFF ? 0x7FFFFFFF : (uint32_t)ms;
}
static uint32_t tm_ended_ms;
// Ringing — the screen stays up; Timer ended — 20 s more, then the usual idle to Always On
static bool tm_busy() { return tm_ring == 1 || (tm_ring == 2 && halo_ms() - tm_ended_ms < 20000); }

static void tm_fmt_hms(char *out, int n, int64_t s) {  // 05:00, 1:05:00
  if (s >= 3600) snprintf(out, n, "%d:%02d:%02d", (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
  else snprintf(out, n, "%02d:%02d", (int)(s / 60), (int)(s % 60));
}
static void tm_fmt_tile(char *num, char *unit, uint32_t s) {  // a tile: "5" MIN, "3:30" MIN, "2" H, "1:30" H
  if (s >= 3600) {
    if (s % 3600 == 0) snprintf(num, 8, "%u", (unsigned)(s / 3600));
    else snprintf(num, 8, "%u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60));
    strcpy(unit, TR(FL_TIMER, "H", "Ч"));
  } else {
    if (s % 60 == 0) snprintf(num, 8, "%u", (unsigned)(s / 60));
    else snprintf(num, 8, "%u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
    strcpy(unit, s < 60 ? TR(FL_TIMER, "SEC", "СЕК") : TR(FL_TIMER, "MIN", "МИН"));
    if (s < 60) snprintf(num, 8, "%u", (unsigned)s);
  }
}
static void tm_fmt_clock(char *out, int n, time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  snprintf(out, n, "%02d:%02d", lt.tm_hour, lt.tm_min);
}


// ---------- The screen's state ----------
enum { TP_LIST, TP_NEW, TP_RUN };
enum { TB_TILE0, TB_ADD = TB_TILE0 + TM_MAX, TB_X0, TB_DONE = TB_X0 + TM_MAX, TB_CANCEL, TB_START, TB_PAUSE, TB_STOP, TB_PLUS,
       TB_N };
static int tm_page = TP_LIST;
static bool tm_edit;
static HaloSpring tm_page_in, tm_edit_k;
static HaloSpringK K_TM;
static Press tm_press[TB_N];
static int tm_armed = -1;
static bool tm_active, tm_long_done;
static uint32_t tm_seen;
static HaloView tm_v;
static float tm_amb;  // power.h's spring, from timer_over_layout: past 0 — on the way to Always On (nothing moves then)

// The kitchen dial: minutes, wound by the finger round the ring
#define TM_DIAL_MAX 120
static float tm_dial = 5;     // minutes, fractional while the finger winds
static int tm_dial_m = 5;     // the whole minutes (what Start takes; the motor ticks on each new one)
static bool tm_dial_held;
static float tm_dial_a;       // the finger's last angle (radians from 12 o'clock)
static uint8_t tm_dial_owner;
static uint32_t tm_tick_ms;

static void tm_open(int page) {
  tm_page = page, tm_armed = -1, tm_edit = false;
  halo_spring_set(tm_page_in, 0), tm_page_in.target = 1;
}

// ---------- Places (the mockup's numbers, from the screen's size: wide 502 × 410, upright 410 × 502) ----------
#define TM_W ((float)HALO_W)
#define TM_H ((float)HALO_H)
#define TM_CX (TM_W / 2)
#define TM_WIDE (HALO_W > HALO_H)
#define TM_GRID_L (TM_WIDE ? 40.0f : 30.0f)
#define TM_GRID_T (TM_WIDE ? 76.0f : 86.0f)
#define TM_GRID_B (TM_WIDE ? 40.0f : 50.0f)
static void tm_tile_place(int i, float &x, float &y, float &w, float &h) {
  const int cols = TM_WIDE ? 3 : 2, rows = TM_WIDE ? 2 : 3;
  const float L = TM_GRID_L, T = TM_GRID_T, R = L, B = TM_GRID_B, gap = 10;
  w = (TM_W - L - R - gap * (cols - 1)) / cols, h = (TM_H - T - B - gap * (rows - 1)) / rows;
  x = L + (i % cols) * (w + gap) + w / 2, y = T + (i / cols) * (h + gap) + h / 2;
}
#define TM_IN 14.0f                 // from the screen's edge
#ifdef HALO_GLASS_R
#define TM_GR (HALO_GLASS_R - TM_IN)  // the outer corners: the glass's, 14 px in
#else
#define TM_GR 40.0f
#endif
#define TM_BH 108.0f                // the bottom buttons' height
#define TM_GAP 8.0f
#define TM_BTN_Y (TM_H - TM_IN - TM_BH / 2)
// New timer (watch206-timer-redo15.html, set 4 "the kitchen dial"): wide — the dial at the left, Start (tall) and ×
// in a column at the right; upright — the dial on top, × and Start along the bottom. Each button: its box (middle, size)
#define TM_DIAL_R 170.0f            // the ticks' outer edge
#define TM_DIAL_RING 129.0f         // the ring's middle line (30 px thick)
static void tm_dial_place(float &cx, float &cy, float st[4], float cn[4]) {
  if (TM_WIDE) {
    cx = 24 + 175, cy = TM_H / 2;
    const float x0 = 388, x1 = TM_W - TM_IN, split = 246;
    st[0] = (x0 + x1) / 2, st[1] = (TM_IN + split) / 2, st[2] = x1 - x0, st[3] = split - TM_IN;
    cn[0] = st[0], cn[1] = (split + TM_GAP + TM_H - TM_IN) / 2, cn[2] = st[2], cn[3] = TM_H - TM_IN - split - TM_GAP;
  } else {
    cx = TM_CX, cy = 14 + 182;
    const float xw = 130;
    cn[0] = TM_IN + xw / 2, cn[1] = TM_BTN_Y, cn[2] = xw, cn[3] = TM_BH;
    st[2] = TM_W - 2 * TM_IN - xw - TM_GAP, st[0] = TM_IN + xw + TM_GAP + st[2] / 2, st[1] = TM_BTN_Y, st[3] = TM_BH;
  }
}
// Running (watch206-timer-run10.html, take 1 "as the dial", 12 Dec 2026): the dial of the new timer — its ticks, its
// ring (what is left), the time in it; the buttons where Start and × were: wide — a column of three, Pause (orange,
// its top right along the glass), +1, Stop (its bottom right along it); upright — a row of three at the bottom.
// Each button's box: middle x, y, w, h
static void tm_run_place(float &cx, float &cy, float bx[3][4]) {  // [0] Pause, [1] +1, [2] Stop
  float st[4], cn[4];
  tm_dial_place(cx, cy, st, cn);
  if (TM_WIDE) {
    const float x = st[0], w = st[2], y0 = TM_IN, y1 = 164, y2 = 172, y3 = 276, y4 = 284, y5 = TM_H - TM_IN;
    const float b[3][4] = {{x, (y0 + y1) / 2, w, y1 - y0}, {x, (y2 + y3) / 2, w, y3 - y2}, {x, (y4 + y5) / 2, w, y5 - y4}};
    memcpy(bx, b, sizeof b);
  } else {  // Stop | Pause | +1 along the bottom
    const float sw = 120, pw = TM_W - 2 * TM_IN - 2 * sw - 2 * TM_GAP;
    const float b[3][4] = {{TM_IN + sw + TM_GAP + pw / 2, TM_BTN_Y, pw, TM_BH}, {TM_W - TM_IN - sw / 2, TM_BTN_Y, sw, TM_BH},
                           {TM_IN + sw / 2, TM_BTN_Y, sw, TM_BH}};
    memcpy(bx, b, sizeof b);
  }
}

// ---------- The parts: the studio's FL_TPART layers on Timer's screen (12 Dec 2026, the user's word) ----------
// Every element of every Timer screen is a layer of its own (studio.py TIMER_PARTS, state.js TIMER_PARTS — the same
// order; its p2): moved (dx, dy), sized about its middle (k — a text's font is made that much bigger: font, font2),
// stretched (a plate's width and height, a ring's thickness, a tick's length: p3 = width % + 1000 × height %), its
// corners (p = inner + 1 + 1000 × (outer + 1), px; 0 — the mockup's), its colors; p2 + 256 — hidden. None on the
// screen — each at its place, in its colors (the watch as it was). The screens — the studio's pages (TV_*): one still
// copy of the engine each (timer_pin_page); a part's box goes to its layer's run — the editor picks and drags it.
// The tiles' parts (their number, unit, "+", ×) follow the tiles: placed in each tile, sized by the tiles' size too
enum : uint8_t {
  TPT_TILES, TPT_TNUM, TPT_TUNIT, TPT_ADD, TPT_XB, TPT_DONE,         // the list (and Edit)
  TPT_TICKS, TPT_RING,                                           // the dial: New timer, Running, Paused
  TPT_NNUM, TPT_NCAP, TPT_START, TPT_CANCEL,                       // New timer
  TPT_RTIME, TPT_ROF, TPT_PAUSE, TPT_PLUS, TPT_STOP,                // Running, Paused
  TPT_RIPPLES, TPT_ULABEL, TPT_ULEN, TPT_UOVER, TPT_UPLUS, TPT_USTOP, // Time's up
  TPT_ETITLE, TPT_ETIME, TPT_ELEN, TPT_ERESTART, TPT_EOK,           // Timer ended
  TPT_ACLOCK, TPT_AMIN, TPT_AENDS,                                // Always On
  TPT_N, TPT_NONE = TPT_N                                         // (TPT_NONE: not a part — the black, the top line)
};
// The studio's pages (state.js TIMER_PAGES — the same order)
enum { TV_LIST, TV_EDIT, TV_NEW, TV_RUN, TV_PAUSED, TV_UP, TV_ENDED, TV_AOD, TV_N };
static const uint32_t TPT_COL[TPT_N][3] = {
    {TM_TILE, 0, 0}, {TM_TEXT, 0, 0}, {TM_DIM, 0, 0}, {TM_GREY, TM_ACC, 0x000000}, {TM_RED, 0x000000, 0}, {TM_ACC, 0, 0},
    {0x77777C, 0x3A3A3F, 0}, {TM_ACC, TM_TRACK, 0x8A5A2A},
    {TM_TEXT, 0, 0}, {TM_DIM, 0, 0}, {TM_ACC, 0x000000, 0}, {TM_GREY, TM_TEXT, 0},
    {TM_TEXT, TM_DIM, 0}, {TM_DIM, 0, 0}, {TM_ACC, 0x000000, 0}, {TM_GREY, TM_TEXT, TM_DIM}, {TM_GREY, TM_TEXT, 0},
    {TM_ACC, 0, 0}, {TM_ACC, 0, 0}, {TM_TEXT, 0, 0}, {TM_ACC, 0, 0}, {TM_GREY, TM_TEXT, 0}, {TM_ACC, 0x000000, 0},
    {TM_ACC, TM_ACC, 0}, {TM_TEXT, 0, 0}, {TM_DIM, 0, 0}, {TM_GREY, TM_TEXT, 0}, {TM_ACC, 0x000000, 0},
    {TM_TEXT, TM_DIM, 0}, {TM_ACC, TM_DIM, 0}, {TM_DIM, 0, 0}};
// Each part's fonts — what its font and font2 are made from (studio.py: the same size × its size)
static const HaloFont *const TPT_F[TPT_N][2] = {
    {nullptr, nullptr}, {&gl_tm_n64, nullptr}, {&gl_tm_t18, nullptr}, {&gl_tm_ic44, nullptr}, {&gl_tm_ic30, nullptr},
    {&gl_tm_t24, nullptr},
    {nullptr, nullptr}, {nullptr, nullptr},
    {&gl_tm_n120, nullptr}, {&gl_tm_t18, nullptr}, {&gl_tm_t30, &gl_tm_ic30}, {&gl_tm_ic30, nullptr},
    {&gl_tm_n120, nullptr}, {&gl_tm_t18, nullptr}, {&gl_tm_ic30, nullptr}, {&gl_tm_t30, &gl_tm_t18}, {&gl_tm_ic30, nullptr},
    {nullptr, nullptr}, {&gl_tm_t18, nullptr}, {&gl_tm_n120, nullptr}, {&gl_tm_t24, nullptr}, {&gl_tm_t30, nullptr},
    {&gl_tm_t30, &gl_tm_ic30},
    {&gl_tm_t24, &gl_tm_ic30}, {&gl_tm_n120, nullptr}, {&gl_tm_t18, nullptr}, {&gl_tm_t30, nullptr}, {&gl_tm_t30, nullptr},
    {&gl_tm_t24, &gl_tm_t18}, {&gl_tm_n180, &gl_tm_t30}, {&gl_tm_t24, &gl_tm_ic30}};
struct TmPart {
  float dx, dy, k, sw, sh, ri, ro;  // k — with the tiles' size for their parts; ri, ro: -1 — the mockup's corners
  uint32_t c[3];
  const HaloFont *f[2];             // made at the size (k) by the studio; none — the built-in one, scaled
  bool on;
  int8_t layer;
  float box[4];
};
static TmPart tpt[TPT_N + 1];
static FaceScreen *tm_scr;  // the screen with the Timer layer (its parts' layers)
static int tm_li = -1;
static void tm_find_scr() {  // (kept while it stays; else looked for — a Load, Live, the studio's every change)
  if (tm_scr && tm_li >= 0 && tm_li < tm_scr->n && tm_scr->layers[tm_li].kind == FL_TIMER) return;
  tm_scr = nullptr, tm_li = -1;
  for (int s = 0; s < face_scr_n && !tm_scr; s++)
    for (int i = 0; i < face_scr[s].n; i++)
      if (face_scr[s].layers[i].kind == FL_TIMER) { tm_scr = &face_scr[s], tm_li = i; break; }
}
static void tm_parts_read() {
  for (int q = 0; q <= TPT_N; q++) {
    TmPart &p = tpt[q];
    p.dx = p.dy = 0, p.k = p.sw = p.sh = 1, p.ri = p.ro = -1, p.f[0] = p.f[1] = nullptr, p.on = true, p.layer = -1;
    for (int j = 0; j < 3; j++) p.c[j] = q < TPT_N ? TPT_COL[q][j] : 0;
  }
  tm_find_scr();
  if (!tm_scr) return;
  for (int j = 0; j < tm_scr->n; j++) {
    const FaceLayer &Q = tm_scr->layers[j];
    if (Q.kind != FL_TPART) continue;
    const int code = (int)(Q.p2 + 0.5f), q = code & 255;
    if (q < 0 || q >= TPT_N) continue;
    TmPart &p = tpt[q];
    const int st = (int)(Q.p3 + 0.5f), rr = (int)(Q.p + 0.5f);
    p.dx = Q.dx, p.dy = Q.dy, p.k = Q.k > 0.05f ? Q.k : 1;
    p.sw = st % 1000 ? (st % 1000) / 100.0f : 1, p.sh = st / 1000 ? (st / 1000) / 100.0f : 1;
    p.ri = rr % 1000 ? rr % 1000 - 1.0f : -1, p.ro = rr / 1000 ? rr / 1000 - 1.0f : -1;
    p.c[0] = Q.color, p.c[1] = Q.color2, p.c[2] = Q.color3;
    p.f[0] = Q.font, p.f[1] = Q.font2, p.on = !Q.hidden && code < 256, p.layer = (int8_t)j;
  }
  const float tk = tpt[TPT_TILES].k;  // (the tiles' parts: sized with the tiles)
  tpt[TPT_TNUM].k *= tk, tpt[TPT_TUNIT].k *= tk, tpt[TPT_ADD].k *= tk, tpt[TPT_XB].k *= tk;
}

// ---------- Drawing: one pool of items, the page's (the rest hidden) ----------
// The items live in PSRAM (made in timer_build: ~16 KB that the visits' internal memory cannot spare)
static HaloItem *tm_items(int n) {
  void *p = nullptr;
#ifndef __EMSCRIPTEN__
  p = heap_caps_calloc(n, sizeof(HaloItem), MALLOC_CAP_SPIRAM);
#endif
  if (!p) p = calloc(n, sizeof(HaloItem));
  HaloItem *it = (HaloItem *)p;
  for (int k = 0; k < n; k++) new (it + k) HaloItem();
  return it;
}
// A pool: its items and whose part each is (the screen's own, Time's up over everything — timer_over_layout)
struct TmPool {
  HaloItem *it;
  uint8_t part[96];
  int n, max;
};
#define TM_IT 96
#define TM_OV_IT 40
static TmPool tm_P = {nullptr, {}, 0, TM_IT}, tm_OV = {nullptr, {}, 0, TM_OV_IT}, *tm_pool = &tm_P;
static float tm_mid_n180, tm_mid_t30, tm_mid_n64, tm_mid_n120, tm_mid_t24, tm_mid_t18, tm_mid_ic30, tm_mid_ic44;
static char tm_tile_num[TM_MAX][8], tm_tile_unit[TM_MAX][8], tm_time_s[12], tm_of_s[24], tm_dial_s[8];
static char tm_ring_s[12], tm_end_s[8], tm_ended_len_s[32];  // (units and words: room for Russian, 2 bytes a letter)

// The part the items are made for now, and its middle — what its dx, dy move and its size is about
static int tm_cq = TPT_NONE;
static float tm_ax, tm_ay;
static void tm_part(int q, float ax, float ay) { tm_cq = q, tm_ax = ax, tm_ay = ay; }
static inline const TmPart &tq() { return tpt[tm_cq]; }
static inline float tm_X(float x) { return tm_ax + tq().dx + (x - tm_ax) * tq().k; }
static inline float tm_Y(float y) { return tm_ay + tq().dy + (y - tm_ay) * tq().k; }
static inline float tm_A(float a) { return tq().on ? a : 0; }
static inline uint32_t tm_c(int j) { return tq().c[j]; }
static inline float tm_ri(float def) { return tq().ri >= 0 ? tq().ri : def * tq().k; }  // a plate's corners
static inline float tm_ro(float def) { return tq().ro >= 0 ? tq().ro : def * tq().k; }  // its corners along the glass

static HaloItem &tm_new() {
  TmPool &P = *tm_pool;
  const int i = P.n < P.max ? P.n++ : P.max - 1;
  P.part[i] = (uint8_t)tm_cq;
  return P.it[i];
}
static float tm_sc(int b) { return 1 - 0.07f * halo_clamp01(tm_press[b].s.x); }
// A plate with its own radius at each corner (Halo's HI_RRECT4): top left, top right, bottom right, bottom left; its
// middle, size and stretch the part's (the radii as given: tm_ri, tm_ro)
static HaloItem &tm_plate(float x, float y, float w, float h, float tl, float tr, float br, float bl, uint32_t c, float a = 1) {
  HaloItem &it = tm_new();
  const float pw = w * tq().k * tq().sw, ph = h * tq().k * tq().sh, rm = fminf(pw, ph) / 2;
  it.kind = HI_RRECT4, it.x = tm_X(x), it.y = tm_Y(y), it.w = pw, it.h = ph, it.scale = 1;
  it.r = fminf(tl, rm), it.a0 = fminf(tr, rm), it.a1 = fminf(br, rm), it.v = fminf(bl, rm);
  it.color = c, it.alpha = tm_A(a), it.on_black = true, it.on = nullptr;
  return it;
}
static HaloItem &tm_circle(float x, float y, float r, uint32_t c, float a = 1) {
  HaloItem &it = tm_new();
  it.kind = HI_CIRCLE, it.x = tm_X(x), it.y = tm_Y(y), it.r = r * tq().k, it.scale = 1, it.color = c, it.alpha = tm_A(a);
  it.on_black = true, it.on = nullptr;
  return it;
}
// A text of the part: its own font if the studio made one (at base × its size), else the base one scaled
static const HaloFont &tm_font(const HaloFont &f, float &sc) {
  const TmPart &p = tq();
  const HaloFont *use = &f;
  if (tm_cq < TPT_N)
    for (int j = 0; j < 2; j++)
      if (TPT_F[tm_cq][j] == &f && p.f[j]) use = p.f[j];
  sc *= p.k * f.size / (float)use->size;  // (a new size still on its way: the old font, at the size asked)
  return *use;
}
static HaloItem &tm_text(const HaloFont &f0, const char *s, float mid, float x, float y, uint32_t c, float a = 1,
                         const HaloItem *on = &halo_black, float sc = 1, int align = 1, int spacing = 0) {
  HaloItem &it = tm_new();
  const HaloFont &f = tm_font(f0, sc);
  gl_text_mid(it, f, s, mid * f.size / f0.size, tm_X(x), tm_Y(y), sc, c, tm_A(a), on && tq().on ? on : &halo_black);
  it.align = align, it.spacing = spacing;
  return it;
}
static float tm_tw(const HaloFont &f0, const char *s, float sc = 1, int spacing = 0) {  // its width as tm_text draws it
  const HaloFont &f = tm_font(f0, sc);
  return halo_text_width(f, s, spacing) * sc;
}
// The black under everything (Time's up, Always On: over the face) — not a part
static HaloItem &tm_black(float a) {
  const int q = tm_cq;
  tm_cq = TPT_NONE;
  HaloItem &bg = tm_new();
  tm_cq = q;
  bg.kind = HI_RRECT, bg.x = TM_CX, bg.y = TM_H / 2, bg.w = TM_W, bg.h = TM_H, bg.r = 0, bg.scale = 1, bg.color = 0;
  bg.alpha = a, bg.on_black = true, bg.on = nullptr;
  return bg;
}

// Where the finger finds each button: middle x, y, half its width and height (as laid out, unpressed; 0 — none)
static float tm_hb[TB_N][4];
static void tm_hb_set(float *b, float x, float y, float w, float h) {
  if (!tq().on) return;
  b[0] = tm_X(x), b[1] = tm_Y(y), b[2] = w * tq().k * tq().sw / 2 + TM_GAP / 2, b[3] = h * tq().k * tq().sh / 2 + TM_GAP / 2;
}
static float tm_dial_c[3] = {-1, 0, 0};  // the dial as laid out: its middle, its reach (the finger winds it inside)

#ifdef HAS_APPHEAD
static AppHead tm_head;  // the list's top line: the gallery's (apphead.h); Done — where the time is
static bool tm_head_on;
#endif
static void tm_layout_list(float a, bool edit, float ek) {
  tm_part(TPT_NONE, 0, 0);
#ifdef HAS_APPHEAD
  tm_head_on = true;
  ah_layout(tm_head, edit ? TR(FL_TIMER, "Edit", "Правка") : TR(FL_TIMER, "Timer", "Таймер"), 0, a, tm_v, 1 - ek);
  const float dnx = AH_TIME_R, dny = AH_Y;
#else
  tm_text(gl_tm_t24, edit ? TR(FL_TIMER, "Edit", "Правка") : TR(FL_TIMER, "Timer", "Таймер"), tm_mid_t24, edit ? 64 : TM_CX, 34, TM_DIM, a, &halo_black, 1, edit ? 0 : 1);
  const float dnx = TM_W - 64, dny = 34;
#endif
  if (ek > 0.01f) {
    tm_part(TPT_DONE, dnx, dny);
    tm_text(gl_tm_t24, TR(FL_TIMER, "Done", "Готово"), tm_mid_t24, dnx, dny, tm_c(0), a * ek, &halo_black, 1, 2);
    if (edit) tm_hb_set(tm_hb[TB_DONE], dnx - 30, dny, 90, 44);
  }
  const float t = tm_pin >= 0 ? 0.3f : (halo_ms() % 600000) / 1000.0f;  // (the studio's still page: the wiggle stands)
  const int cols = TM_WIDE ? 3 : 2, last = 5;  // (the grid's cells: 0 — top left, cols−1 — top right…)
  const float gx = TM_CX, gy = (TM_GRID_T + TM_H - TM_GRID_B) / 2;  // (the tiles' middle: what their size is about)
  const TmPart &T = tpt[TPT_TILES];
  for (int i = 0; i <= tm_ntiles && i < TM_MAX + 1; i++) {
    float x, y, w, h;
    tm_tile_place(i, x, y, w, h);
    const bool add = i == tm_ntiles;  // ("+" is always there: the sixth cell, after at most TM_MAX tiles)
    const int b = add ? TB_ADD : TB_TILE0 + i;
    // the tile in the tiles' place and size (the mockup's tile, layout 2: corners 34, the grid's four outer ones 74
    // — along the glass)
    tm_part(TPT_TILES, gx, gy);
    const float tx = tm_X(x), ty = tm_Y(y), TW = w * T.sw, TH = h * T.sh;  // (its middle; its size before the size)
    const float k = tm_sc(b);
    // edit: each tile shakes its own way (the mockup tilts them; a plate cannot turn — a small circle of a shake)
    const float ph = t * 2 * HALO_PI * 3.3f + i * 1.7f;
    const float wx = add ? 0 : ek * 1.8f * sinf(ph), wy = add ? 0 : ek * 1.2f * cosf(ph * 1.3f);
    if (add) {  // "+": an outline (3 px of the grey), black inside — a part of its own, in the tiles' cell
      tm_part(TPT_ADD, tx, ty);
      const float r = tm_ri(34) * k, R = tm_ro(74) * k;
      const float tl = i == 0 ? R : r, tr = i == cols - 1 ? R : r, bl = i == last + 1 - cols ? R : r, br = i == last ? R : r;
      HaloItem &ol = tm_plate(tx, ty, TW * k, TH * k, tl, tr, br, bl, tm_c(0), a);
      const float in = 6 / (tq().k * tq().sw), inh = 6 / (tq().k * tq().sh);  // (3 px each side, whatever the size)
      HaloItem &bk = tm_plate(tx, ty, TW * k - in, TH * k - inh, fmaxf(0, ol.r - 3), fmaxf(0, ol.a0 - 3), fmaxf(0, ol.a1 - 3),
                              fmaxf(0, ol.v - 3), tm_c(2), a);
      tm_text(gl_tm_ic44, TM_IC_PLUS, tm_mid_ic44, tx, ty, tm_c(1), a, &bk, k);
      if (!edit) tm_hb_set(tm_hb[TB_ADD], tx, ty, TW, TH);
      continue;
    }
    const float r = tm_ri(34) * k, R = tm_ro(74) * k;
    const float tl = i == 0 ? R : r, tr = i == cols - 1 ? R : r, bl = i == last + 1 - cols ? R : r, br = i == last ? R : r;
    tm_part(TPT_TILES, tx - T.dx, ty - T.dy);  // (about its own middle — moved already: its size is the tiles')
    HaloItem &pl = tm_plate(tx - T.dx, ty - T.dy, w * k, h * k, tl, tr, br, bl, tm_c(0), a);
    pl.x += wx, pl.y += wy;
    tm_hb_set(tm_hb[b], tx - T.dx, ty - T.dy, w, h);
    const HaloItem *on = T.on ? &pl : &halo_black;
    tm_part(TPT_TNUM, tx + wx, ty + wy);
    tm_text(gl_tm_n64, tm_tile_num[i], tm_mid_n64, tx + wx, ty + wy - 10, tm_c(0), a, on, 0.8f * k);
    tm_part(TPT_TUNIT, tx + wx, ty + wy);
    tm_text(gl_tm_t18, tm_tile_unit[i], tm_mid_t18, tx + wx, ty + wy + 30, tm_c(0), a, on, k, 1, 1);
    if (ek > 0.01f) {  // the ×: at the tile's top right (the mockup's: 36 px, 6 px in)
      const float xs = tm_sc(TB_X0 + i), cx = tx + wx + (w * T.sw / 2 - 24) * T.k, cy = ty + wy + (-h * T.sh / 2 + 24) * T.k;
      tm_part(TPT_XB, cx, cy);
      HaloItem &xc = tm_circle(cx, cy, 18 * ek * xs, tm_c(0), a);
      tm_text(gl_tm_ic30, TM_IC_X, tm_mid_ic30, cx, cy, tm_c(1), a * ek, &xc, 0.6f * ek * xs);
      if (edit) tm_hb_set(tm_hb[TB_X0 + i], cx, cy, 52, 52);
    }
  }
}

static float tm_sin60[60], tm_cos60[60];  // the ticks' directions (timer_build)
static void tm_ticks(float cx, float cy, float a) {  // (the part TPT_TICKS, about the dial's middle)
  // the ticks: 60, every fifth longer and lighter. Halo has no lines: a tick is a bit of a huge circle (R0 600 px —
  // 0.07 px off straight), its centre off to the side, so the bit runs along the dial's radius; round ends as a line's
  const TmPart &p = tq();
  const float X = tm_X(cx), Y = tm_Y(cy), Rd = TM_DIAL_R * p.k;
  for (int i = 0; i < 60; i++) {
    const bool major = i % 5 == 0;
    const float l = (major ? 18 : 8) * p.k * p.sh, hw = (major ? 2 : 1) * p.k * p.sw, R0 = 600, th = i * (2 * HALO_PI / 60);
    const float ux = tm_sin60[i], uy = -tm_cos60[i];         // along the radius
    const float mx = X + ux * (Rd - l / 2), my = Y + uy * (Rd - l / 2);
    float ph = th + HALO_PI / 2;                              // from the far centre the tick's middle lies at th + 90°
    if (ph >= 2 * HALO_PI) ph -= 2 * HALO_PI;
    HaloItem &t = tm_new();
    t.kind = HI_ARC, t.x = mx - tm_cos60[i] * R0, t.y = my - tm_sin60[i] * R0, t.r = R0, t.w = 2 * hw;
    t.a0 = ph - l / 2 / R0, t.a1 = ph + l / 2 / R0, t.scale = 1;
    if (t.a0 < 0) t.a0 += 2 * HALO_PI, t.a1 += 2 * HALO_PI;
    t.color = major ? p.c[0] : p.c[1], t.alpha = tm_A(a), t.on_black = true, t.on = nullptr;
  }
}
static HaloItem &tm_ring_it(float cx, float cy, float r, float w, float v, uint32_t c, uint32_t c2, float a) {  // (the part's)
  HaloItem &rg = tm_new();
  rg.kind = HI_RING, rg.x = tm_X(cx), rg.y = tm_Y(cy), rg.r = r * tq().k, rg.w = w * tq().k * tq().sh, rg.v = v, rg.scale = 1;
  rg.color = c, rg.color2 = c2, rg.alpha = tm_A(a), rg.on_black = true, rg.on = nullptr;
  return rg;
}
// The dial's ticks and ring (New timer, Running): m — the minutes it shows, frac — the first ring's share
static void tm_dial_draw(float cx, float cy, float frac, float m2, uint32_t col, float a) {
  tm_part(TPT_TICKS, cx, cy);
  tm_ticks(cx, cy, a);
  tm_part(TPT_RING, cx, cy);
  tm_ring_it(cx, cy, TM_DIAL_RING, 30, frac, col, tm_c(1), a);
  if (m2 > 0.0001f) tm_ring_it(cx, cy, 101, 18, m2, col, 0, a);  // (the second hour: a thinner ring inside)
  tm_dial_c[0] = tm_X(cx), tm_dial_c[1] = tm_Y(cy), tm_dial_c[2] = TM_DIAL_R * tq().k;
}
// A button: its plate (corners: inner ri, along the glass ro — the bits of outer: 1 top left, 2 top right, 4 bottom
// right, 8 bottom left), pressed by ps. The part's middle is the button's
static HaloItem &tm_button(int b, const float bx[4], int outer, uint32_t c, float a) {
  tm_hb_set(tm_hb[b], bx[0], bx[1], bx[2], bx[3]);
  const float ps = tm_sc(b), r = tm_ri(24) * ps, G = tm_ro(TM_GR) * ps;
  return tm_plate(bx[0], bx[1], bx[2] * ps, bx[3] * ps, outer & 1 ? G : r, outer & 2 ? G : r, outer & 4 ? G : r,
                  outer & 8 ? G : r, c, a);
}

static void tm_layout_new(float a) {
  float cx, cy, st[4], cn[4];
  tm_dial_place(cx, cy, st, cn);
  const float m = tm_dial;  // (the first hour — a full turn, the second one — a thinner ring inside)
  tm_part(TPT_RING, cx, cy);
  tm_dial_draw(cx, cy, halo_clamp01(m / 60), m > 60.01f ? halo_clamp01((m - 60) / 60) : 0, tm_c(0), a);
  // the minutes in the middle (an hour and more: 1:15, H)
  if (tm_dial_m < 60) snprintf(tm_dial_s, sizeof tm_dial_s, "%d", tm_dial_m);
  else snprintf(tm_dial_s, sizeof tm_dial_s, "%d:%02d", tm_dial_m / 60, tm_dial_m % 60);
  tm_part(TPT_NNUM, cx, cy - 10);
  tm_text(gl_tm_n120, tm_dial_s, tm_mid_n120, cx, cy - 10, tm_c(0), a, &halo_black, tm_dial_m < 60 ? 0.92f : 0.62f);
  tm_part(TPT_NCAP, cx, cy + 58);
  tm_text(gl_tm_t18, tm_dial_m < 60 ? TR(FL_TIMER, "MIN", "МИН") : TR(FL_TIMER, "H : MIN", "Ч : МИН"), tm_mid_t18, cx, cy + 58, tm_c(0), a, &halo_black, 1, 1, 1);
  // Start and ×: their outer corners along the glass
  const float sk = tm_sc(TB_START), xk = tm_sc(TB_CANCEL);
  tm_part(TPT_START, st[0], st[1]);
  HaloItem &sp = tm_button(TB_START, st, TM_WIDE ? 2 : 4, tm_c(0), a);
  if (TM_WIDE) {
    tm_text(gl_tm_ic30, TM_IC_PLAY, tm_mid_ic30, st[0], st[1] - 18 * sk, tm_c(1), a, &sp, 1.25f * sk);
    tm_text(gl_tm_t30, TR(FL_TIMER, "Start", "Старт"), tm_mid_t30, st[0], st[1] + 26 * sk, tm_c(1), a, &sp, 0.8f * sk);
  } else {
    tm_text(gl_tm_ic30, TM_IC_PLAY, tm_mid_ic30, st[0] - 50 * sk, st[1], tm_c(1), a, &sp, 0.9f * sk);
    tm_text(gl_tm_t30, TR(FL_TIMER, "Start", "Старт"), tm_mid_t30, st[0] + 14 * sk, st[1], tm_c(1), a, &sp, sk);
  }
  tm_part(TPT_CANCEL, cn[0], cn[1]);
  HaloItem &cp = tm_button(TB_CANCEL, cn, TM_WIDE ? 4 : 8, tm_c(0), a);
  tm_text(gl_tm_ic30, TM_IC_X, tm_mid_ic30, cn[0], cn[1], tm_c(1), a, &cp, 1.1f * xk);
}

static void tm_layout_run(float a, bool paused) {
  float cx, cy, bx[3][4];
  tm_run_place(cx, cy, bx);
  const int64_t left = tm_left();
  const uint32_t dur = tm_pin >= 0 ? TM_DEMO_DUR_S : tm_dur_s;
  const float frac = dur ? halo_clamp01((float)left / (dur * 1000.0f)) : 0;
  tm_part(TPT_RING, cx, cy);
  tm_dial_draw(cx, cy, frac, 0, paused ? tm_c(2) : tm_c(0), a);
  const float big = left >= 3600000 ? 0.5f : 0.67f;  // (80 px; an hour and more — 1:05:00 smaller)
  tm_part(TPT_RTIME, cx, cy - 10);
  tm_text(gl_tm_n120, tm_time_s, tm_mid_n120, cx, cy - 10, paused ? tm_c(1) : tm_c(0), a, &halo_black, big);
  tm_part(TPT_ROF, cx, cy + 46);
  tm_text(gl_tm_t18, tm_of_s, tm_mid_t18, cx, cy + 46, tm_c(0), a, &halo_black, 1, 1, 2);
  for (int i = 0; i < 3; i++) {  // (the outer corners along the glass)
    const int b = i == 0 ? TB_PAUSE : i == 1 ? TB_PLUS : TB_STOP, q = i == 0 ? TPT_PAUSE : i == 1 ? TPT_PLUS : TPT_STOP;
    const float k = tm_sc(b), x = bx[i][0], y = bx[i][1];
    const int outer = TM_WIDE ? (i == 0 ? 2 : i == 2 ? 4 : 0) : (i == 2 ? 8 : i == 1 ? 4 : 0);
    tm_part(q, x, y);
    HaloItem &pl = tm_button(b, bx[i], outer, tm_c(0), a);
    if (i == 0) {
      tm_text(gl_tm_ic30, paused ? TM_IC_PLAY : TM_IC_PAUSE, tm_mid_ic30, x, y, tm_c(1), a, &pl, 1.3f * k);
    } else if (i == 1) {  // +1 big, MIN under it
      tm_text(gl_tm_t30, "+1", tm_mid_t30, x, y - 10 * k, tm_c(1), a, &pl, 1.45f * k);
      tm_text(gl_tm_t18, TR(FL_TIMER, "MIN", "МИН"), tm_mid_t18, x, y + 26 * k, tm_c(2), a, &pl, 0.85f * k, 1, 2);
    } else {
      tm_text(gl_tm_ic30, TM_IC_STOP, tm_mid_ic30, x, y, tm_c(1), a, &pl, 1.05f * k);
    }
  }
}

// ---------- Time's up, Timer ended, Always On's own screen: over everything on the watch (timer_over_*), the
// studio's still pages in the screen's own pool ----------
enum { TO_STOP, TO_PLUS, TO_RESTART, TO_OK, TO_N };
static Press tm_ov_press[TO_N];
static int tm_ov_armed = -1;
static float tm_ovb[TO_N][4];  // (as tm_hb)
static uint8_t tm_ov_owner;
static char tm_aod_s[32], tm_over_s[12], tm_now_s[8], tm_date_s[24], tm_left_s[8];

// The bottom pair, 14 px from the glass, its outer corners along it: the left one lw wide, the right one the rest; each
// a part (ql, qr)
static void tm_ov_pair(bool ring, int bl, int ql, const char *sl, int br, int qr, const char *ic, const char *sr, float a) {
  const float lw = ring ? (TM_WIDE ? 170 : 150) : (TM_WIDE ? 200 : 170), rw = TM_W - 2 * TM_IN - lw - TM_GAP;
  const float lk = 1 - 0.07f * halo_clamp01(tm_ov_press[bl].s.x), rk = 1 - 0.07f * halo_clamp01(tm_ov_press[br].s.x);
  const float lx = TM_IN + lw / 2, rx = TM_IN + lw + TM_GAP + rw / 2;
  float *hb;
  tm_part(ql, lx, TM_BTN_Y);
  hb = tm_ovb[bl], hb[2] = 0;
  tm_hb_set(hb, lx, TM_BTN_Y, lw, TM_BH);
  HaloItem &l = tm_plate(lx, TM_BTN_Y, lw * lk, TM_BH * lk, tm_ri(24) * lk, tm_ri(24) * lk, tm_ri(24) * lk, tm_ro(TM_GR) * lk, tm_c(0), a);
  tm_text(gl_tm_t30, sl, tm_mid_t30, lx, TM_BTN_Y, tm_c(1), a, &l, lk);
  tm_part(qr, rx, TM_BTN_Y);
  hb = tm_ovb[br], hb[2] = 0;
  tm_hb_set(hb, rx, TM_BTN_Y, rw, TM_BH);
  HaloItem &r = tm_plate(rx, TM_BTN_Y, rw * rk, TM_BH * rk, tm_ri(24) * rk, tm_ri(24) * rk, tm_ro(TM_GR) * rk, tm_ri(24) * rk, tm_c(0), a);
  if (ic) {  // (the icon and the word as one line, in the middle — in the part's own px: tm_text sizes and moves it)
    const float tw = tm_tw(gl_tm_t30, sr, rk) / tq().k, iw = 26 * rk, g = 12 * rk, x0 = rx - (iw + g + tw) / 2;
    tm_text(gl_tm_ic30, ic, tm_mid_ic30, x0 + iw / 2, TM_BTN_Y, tm_c(1), a, &r, 0.9f * rk);
    tm_text(gl_tm_t30, sr, tm_mid_t30, x0 + iw + g, TM_BTN_Y, tm_c(1), a, &r, rk, 0);
  } else {
    tm_text(gl_tm_t30, sr, tm_mid_t30, rx, TM_BTN_Y, tm_c(1), a, &r, rk);
  }
}
// Time's up (redo15, fire 1 "ripples"): black, orange rings spread from behind the length; t — seconds since the end
static void tm_layout_up(float t, uint32_t past) {
  const float cy = TM_WIDE ? 147 : 190;
  tm_part(TPT_RIPPLES, TM_CX, cy);
  for (int k = 0; k < 3; k++) {  // (they start outside the digits: nothing crosses them)
    float p = t / 1.8f + k / 3.0f;
    p -= (int)p;
    tm_ring_it(TM_CX, cy, 150 + 130 * p, 6, 1, tm_c(0), 0, 0.9f * (1 - p));
  }
  snprintf(tm_over_s, sizeof tm_over_s, "+%u:%02u", (unsigned)(past / 60), (unsigned)(past % 60));
  const uint32_t dur = tm_pin >= 0 ? TM_DEMO_DUR_S : tm_dur_s;
  tm_part(TPT_ULABEL, TM_CX, cy - 80);
  tm_text(gl_tm_t18, TR(FL_TIMER, "TIME'S UP", "ВРЕМЯ ВЫШЛО"), tm_mid_t18, TM_CX, cy - 80, tm_c(0), 1, &halo_black, 1, 1, 2);
  tm_part(TPT_ULEN, TM_CX, cy - 2);
  tm_text(gl_tm_n120, tm_ring_s, tm_mid_n120, TM_CX, cy - 2, tm_c(0), 1, &halo_black, dur >= 3600 ? 0.66f : 0.9f);
  tm_part(TPT_UOVER, TM_CX, cy + 66);
  tm_text(gl_tm_t24, tm_over_s, tm_mid_t24, TM_CX, cy + 66, tm_c(0), 1, &halo_black, 1.08f);
  tm_ov_pair(true, TO_PLUS, TPT_UPLUS, TR(FL_TIMER, "+1 min", "+1 мин"), TO_STOP, TPT_USTOP, TM_IC_STOP,
             TR(FL_TIMER, "Stop", "Стоп"), 1);
}
// Timer ended: the hourglass and its words, the end's time, the length; Restart / OK
static void tm_layout_ended() {
  const float y0 = TM_WIDE ? 80 : 110;
  tm_part(TPT_ETITLE, TM_CX, y0);
  {
    const char *te = TR(FL_TIMER, "Timer ended", "Таймер истёк");
    const float k = tq().k, tw = tm_tw(gl_tm_t24, te) / k, x0 = TM_CX - (24 + 10 + tw) / 2;  // (in its own px)
    tm_text(gl_tm_ic30, TM_IC_HG, tm_mid_ic30, x0 + 12, y0, tm_c(1), 1, &halo_black, 0.85f);
    tm_text(gl_tm_t24, te, tm_mid_t24, x0 + 34, y0, tm_c(0), 1, &halo_black, 1, 0);
  }
  tm_part(TPT_ETIME, TM_CX, y0 + 88);
  tm_text(gl_tm_n120, tm_end_s, tm_mid_n120, TM_CX, y0 + 88, tm_c(0), 1, &halo_black);
  tm_part(TPT_ELEN, TM_CX, y0 + 170);
  tm_text(gl_tm_t18, tm_ended_len_s, tm_mid_t18, TM_CX, y0 + 170, tm_c(0), 1, &halo_black, 1, 1, 2);
  tm_ov_pair(false, TO_RESTART, TPT_ERESTART, TR(FL_TIMER, "Restart", "Заново"), TO_OK, TPT_EOK, nullptr,
             TR(FL_TIMER, "OK", "ОК"), 1);
}
static void tm_fmt_date(char *out, int n, time_t t) {  // FRI 28 AUG (Russian: ПТ 28 АВГ)
  static const char *const WD[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char *const MO[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  struct tm lt;
  localtime_r(&t, &lt);
  if (lang_ru(FL_TIMER)) snprintf(out, n, "%s %d %s", RU_WD2[lt.tm_wday % 7], lt.tm_mday, RU_MON3[lt.tm_mon % 12]);
  else snprintf(out, n, "%s %d %s", WD[lt.tm_wday % 7], lt.tm_mday, MO[lt.tm_mon % 12]);
}
// Always On while it runs (redo15, Always On 1): its own screen over the face — the time and the date, the minutes left
// big, when it ends; k — how far in. Drawn at Always On's one frame a minute, as the face would be
static void tm_layout_aod(float k, bool paused) {
  const time_t now = time(nullptr);
  tm_fmt_clock(tm_now_s, sizeof tm_now_s, now);
  tm_fmt_date(tm_date_s, sizeof tm_date_s, now);
  // (each line in the middle: its parts' widths as drawn, then back into the part's own px — tm_text moves it)
  const float ty = TM_WIDE ? 48 : 66, g = 14;
  tm_part(TPT_ACLOCK, TM_CX, ty);
  {
    const float K = tq().k, w1 = tm_tw(gl_tm_t24, tm_now_s, 1.15f) / K, w2 = tm_tw(gl_tm_t18, tm_date_s, 1.1f, 1) / K;
    const float tx = TM_CX - (w1 + g + w2) / 2;
    tm_text(gl_tm_t24, tm_now_s, tm_mid_t24, tx, ty, tm_c(0), k, &halo_black, 1.15f, 0);
    tm_text(gl_tm_t18, tm_date_s, tm_mid_t18, tx + w1 + g, ty + 1, tm_c(1), k, &halo_black, 1.1f, 0, 1);
  }
  // the minutes left: 2:59 — "3"; the last one "<1"
  const int64_t left = tm_left() / 1000;
  const bool last = left < 60;
  if (last) snprintf(tm_left_s, sizeof tm_left_s, "<1");
  else snprintf(tm_left_s, sizeof tm_left_s, "%d", (int)((left + 59) / 60));
  const float ns = last ? 0.84f : (left > 99 * 60 ? 0.8f : 1), ny = TM_WIDE ? 182 : 236;
  tm_part(TPT_AMIN, TM_CX, ny);
  {
    const float K = tq().k, nw = tm_tw(gl_tm_n180, tm_left_s, ns) / K, mw = tm_tw(gl_tm_t30, TR(FL_TIMER, "min", "мин"), 1.2f) / K, mg = 14;
    const float nx = TM_CX - (nw + mg + mw) / 2;
    const uint32_t nc = paused ? tm_c(1) : tm_c(0);
    tm_text(gl_tm_n180, tm_left_s, tm_mid_n180, nx, ny, nc, k, &halo_black, ns, 0);
    tm_text(gl_tm_t30, TR(FL_TIMER, "min", "мин"), tm_mid_t30, nx + nw + mg, ny + 62 * ns - 8, nc, k, &halo_black, 1.2f, 0);
  }
  // at the bottom: when it ends (paused — "paused")
  char e[8];
  tm_fmt_clock(e, sizeof e, tm_pin >= 0 ? now + TM_DEMO_LEFT_MS / 1000 : tm_end_t);
  if (paused) snprintf(tm_aod_s, sizeof tm_aod_s, "%s", TR(FL_TIMER, "paused", "пауза"));
  else snprintf(tm_aod_s, sizeof tm_aod_s, TR(FL_TIMER, "ends %s", "до %s"), e);
  const float by = TM_H - (TM_WIDE ? 52 : 70);
  tm_part(TPT_AENDS, TM_CX, by);
  {
    const float bw = tm_tw(gl_tm_t24, tm_aod_s) / tq().k, bx = TM_CX - (22 + 10 + bw) / 2;
    tm_text(gl_tm_ic30, TM_IC_HG, tm_mid_ic30, bx + 11, by, tm_c(0), k, &halo_black, 0.72f);
    tm_text(gl_tm_t24, tm_aod_s, tm_mid_t24, bx + 32, by, tm_c(0), k, &halo_black, 1, 0);
  }
}

// ---------- The finger ----------
static bool tm_in(const float *b, float fx, float fy) { return b[2] > 0 && fabsf(fx - b[0]) < b[2] && fabsf(fy - b[1]) < b[3]; }
static bool tm_hit(int b, float fx, float fy) { return tm_in(tm_hb[b], fx, fy); }
static void tm_new_open() {
  tm_dial = 5, tm_dial_m = 5, tm_dial_held = false;
  tm_open(TP_NEW);
}
static void tm_action(int b) {
  if (b >= TB_TILE0 && b < TB_TILE0 + TM_MAX) {
    if (tm_edit) return;
    tm_start(tm_tiles[b - TB_TILE0]), tm_open(TP_RUN);
    return;
  }
  if (b >= TB_X0 && b < TB_X0 + TM_MAX) {
    const int i = b - TB_X0;
    for (int k = i; k < tm_ntiles - 1; k++) tm_tiles[k] = tm_tiles[k + 1];
    tm_ntiles--, tm_save_tiles();
    halo_vibe(30, 60);
    if (!tm_ntiles) tm_edit = false;
    return;
  }
  switch (b) {
    case TB_ADD: tm_new_open(); break;
    case TB_DONE: tm_edit = false; break;
    case TB_CANCEL: tm_open(TP_LIST); break;
    case TB_START: {  // it runs at once; kept as a tile too, if not one yet and there is room
      const uint32_t s = (uint32_t)tm_dial_m * 60;
      if (!s) return tm_open(TP_LIST);
      bool have = false;
      for (int i = 0; i < tm_ntiles; i++) have |= tm_tiles[i] == s;
      if (!have && tm_ntiles < TM_MAX) tm_tiles[tm_ntiles++] = s, tm_save_tiles(), LOG("timer: %u s saved\n", (unsigned)s);
      tm_start(s), tm_open(TP_RUN);
      break;
    }
    case TB_PAUSE: tm_pause(!tm_paused); break;
    case TB_STOP: tm_stop(), tm_open(TP_LIST); break;
    case TB_PLUS: tm_add_min(); break;
  }
}

// The dial: a finger that lands on it (not on the buttons) winds it — the angle it turns, a turn = 60 minutes
static void tm_dial_update() {
  HaloFinger &f = halo_finger;
  if (tm_dial_c[0] < 0) {  // (not laid out yet: the mockup's place)
    float st[4], cn[4];
    tm_dial_place(tm_dial_c[0], tm_dial_c[1], st, cn);
    tm_dial_c[2] = TM_DIAL_R;
  }
  const float cx = tm_dial_c[0], cy = tm_dial_c[1], R = tm_dial_c[2];
  if (f.pressed && !f.owner) {
    const float dx = f.x0 - cx, dy = f.y0 - cy;
    if (dx * dx + dy * dy < (R + 16) * (R + 16) && halo_finger_claim(&tm_dial_owner))
      tm_dial_held = true, tm_dial_a = atan2f(dx, -dy);
  }
  if (tm_dial_held) {
    if (f.down && f.owner == &tm_dial_owner) {
      const float a = atan2f(f.x - cx, -(f.y - cy));
      float d = a - tm_dial_a;
      if (d > HALO_PI) d -= 2 * HALO_PI;
      if (d < -HALO_PI) d += 2 * HALO_PI;
      tm_dial_a = a;
      tm_dial += d * (60 / (2 * HALO_PI));
      if (tm_dial < 1) tm_dial = 1;
      if (tm_dial > TM_DIAL_MAX) tm_dial = TM_DIAL_MAX;
    } else {  // let go: onto the whole minute
      tm_dial_held = false;
    }
  } else {
    tm_dial += (tm_dial_m - tm_dial) * 0.35f;
    if (fabsf(tm_dial - tm_dial_m) < 0.01f) tm_dial = tm_dial_m;
  }
  const int m = tm_round(tm_dial);
  if (m != tm_dial_m) {  // a new minute: the motor's ratchet (not quicker than 30 ms)
    tm_dial_m = m;
    if (halo_ms() - tm_tick_ms >= 30) tm_tick_ms = halo_ms(), halo_vibe(14, 100);
  }
}

// ---------- Time's up's ringing ----------
static void tm_ring_start() {
  tm_on = false, tm_ring = 1, tm_missed = false, tm_ring_ms = halo_ms(), tm_next_ms = tm_ring_ms + 150, tm_cycle = 0;
  tm_fmt_hms(tm_ring_s, sizeof tm_ring_s, tm_dur_s);
  tm_fmt_clock(tm_end_s, sizeof tm_end_s, tm_clock_ok() ? tm_end_t : time(nullptr));
  snprintf(tm_ended_len_s, sizeof tm_ended_len_s, TR(FL_TIMER, "%s TIMER", "ТАЙМЕР %s"), tm_ring_s);
  tm_save_run();
  LOG("timer: time's up (%u s)\n", (unsigned)tm_dur_s);
}
static void tm_ring_tick() {
  if (tm_ring != 1) return;
  const uint32_t now = halo_ms();
  if (now - tm_ring_ms > TM_RING_S * 1000u) {
    halo_vibe_stop(), tm_ring = 2, tm_ended_ms = halo_ms();
    LOG("timer: nobody pressed — ended\n");
    return;
  }
  if ((int32_t)(now - tm_next_ms) >= 0) {  // the pattern again, stronger each time (45 % → full in 4 rounds)
    const int s = min(100, 45 + tm_cycle * 18);
    halo_vibe_pattern(TM_PAT, sizeof TM_PAT / sizeof TM_PAT[0], (uint8_t)s);
    tm_cycle++, tm_next_ms = now + TM_PAT_MS + TM_PAT_GAP;
  }
}
// Which of the studio's pages the watch shows now (TV_*; Try's switch follows it)
static int tm_view() {
  if (tm_pin >= 0) return tm_pin;
  if (tm_ring == 1) return TV_UP;
  if (tm_ring == 2) return TV_ENDED;
  if (tm_amb > 0.5f && tm_on) return TV_AOD;
  if (tm_page == TP_NEW) return TV_NEW;
  if (tm_page == TP_RUN) return tm_paused ? TV_PAUSED : TV_RUN;
  return tm_edit ? TV_EDIT : TV_LIST;
}
// Try's switch: the watch into that page's state, as a finger would bring it there (the list stops a running timer;
// Running — a 20 min timer; Time's up — one that has just ended; Always On — a running one, the studio puts the watch
// to sleep itself)
static void tm_show(int v) {
  halo_vibe_stop();
  if (v != TV_UP && v != TV_ENDED) tm_ring = 0, tm_missed = false;
  switch (v) {
    case TV_LIST: case TV_EDIT:
      if (tm_on) tm_stop();
      tm_open(TP_LIST), tm_edit = v == TV_EDIT && tm_ntiles > 0;
      break;
    case TV_NEW: if (tm_on) tm_stop(); tm_new_open(); break;
    case TV_RUN: case TV_PAUSED: case TV_AOD:
      tm_start(TM_DEMO_DUR_S), tm_open(TP_RUN);
      if (v == TV_PAUSED) tm_pause(true);
      break;
    case TV_UP: case TV_ENDED:
      tm_dur_s = TM_DEMO_DUR_S, tm_end_t = time(nullptr), tm_ring_start();
      if (v == TV_ENDED) halo_vibe_stop(), tm_ring = 2, tm_ended_ms = halo_ms();
      break;
  }
}

// ---------- Build, tick ----------
static void timer_build() {
  K_TM = halo_spring(HALO_M3X_FAST);
  tm_P.it = tm_items(TM_IT), tm_OV.it = tm_items(TM_OV_IT);
  tm_load();
  for (int i = 0; i < 60; i++) tm_sin60[i] = sinf(i * (2 * HALO_PI / 60)), tm_cos60[i] = cosf(i * (2 * HALO_PI / 60));
  tm_mid_n180 = halo_text_mid(gl_tm_n180, "0"), tm_mid_t30 = halo_text_mid(gl_tm_t30, "Stop"), tm_mid_n64 = halo_text_mid(gl_tm_n64, "0"), tm_mid_n120 = halo_text_mid(gl_tm_n120, "0");
  tm_mid_t24 = halo_text_mid(gl_tm_t24, "Timer"), tm_mid_t18 = halo_text_mid(gl_tm_t18, "MIN");
  tm_mid_ic30 = halo_text_mid(gl_tm_ic30, TM_IC_PLUS), tm_mid_ic44 = halo_text_mid(gl_tm_ic44, TM_IC_PLUS);
  halo_spring_set(tm_page_in, 1);
  if (tm_on) tm_page = TP_RUN;
  halo_command("timer", [](const char *a) {
    while (*a == ' ') a++;
    if (!strncmp(a, "start", 5)) tm_start((uint32_t)atoi(a + 5)), tm_page = TP_RUN;
    else if (!strcmp(a, "end") && tm_on && !tm_paused) tm_end_us = tm_now_us();
    else if (!strncmp(a, "add", 3) && tm_ntiles < TM_MAX && atoi(a + 3) > 0) tm_tiles[tm_ntiles++] = atoi(a + 3), tm_save_tiles();
    else if (!strncmp(a, "del", 3) && atoi(a + 3) >= 1 && atoi(a + 3) <= tm_ntiles) tm_action(TB_X0 + atoi(a + 3) - 1);
    else if (!strcmp(a, "stop")) tm_stop(), tm_ring = 0, halo_vibe_stop();
    else if (!strncmp(a, "show", 4)) tm_show(constrain(atoi(a + 4), 0, TV_N - 1));  // (the studio's Try: a page)
    const int64_t s = (tm_left() + 999) / 1000;
    LOG("timer: %s, %lld s left of %u, ring %d, view %d, %d tiles:", tm_on ? (tm_paused ? "paused" : "running") : "off", s,
        (unsigned)tm_dur_s, tm_ring, tm_view(), tm_ntiles);
    for (int i = 0; i < tm_ntiles; i++) LOG(" %u", (unsigned)tm_tiles[i]);
    LOG("\n");
  });
}

// Every frame, whatever is on screen: the end, the ringing, the springs, the strings, the parts
static void timer_tick(float dt) {
  if (tm_due()) tm_ring_start();
  tm_ring_tick();
  if (tm_amb > 0.001f) tm_edit = false;  // (Always On: out of edit — the wiggle would redraw the screen 15 times a second)
  halo_spring_run(tm_page_in, K_TM, dt);
  tm_edit_k.target = tm_edit, halo_spring_run(tm_edit_k, K_TM, dt);
  const HaloFinger &f = halo_finger;
  for (int i = 0; i < TB_N; i++) press_update(tm_press[i], f.down && tm_active && tm_armed == i, dt);
  tm_active = false;
  for (int i = 0; i < TO_N; i++) press_update(tm_ov_press[i], f.down && tm_ov_armed == i, dt);
  tm_parts_read();
  // the strings
  const int64_t s = (tm_left() + 999) / 1000;
  tm_fmt_hms(tm_time_s, sizeof tm_time_s, s);
  char d[12];
  tm_fmt_hms(d, sizeof d, tm_pin >= 0 ? TM_DEMO_DUR_S : tm_dur_s);
  snprintf(tm_of_s, sizeof tm_of_s, TR(FL_TIMER, "OF %s", "ИЗ %s"), d);
  for (int i = 0; i < tm_ntiles; i++) tm_fmt_tile(tm_tile_num[i], tm_tile_unit[i], tm_tiles[i]);
}

static void timer_enter() {
  tm_armed = -1, tm_seen = halo_ms(), tm_edit = false;
  tm_page = tm_on ? TP_RUN : TP_LIST;
}
static void timer_update(float dt) {
  HaloFinger &f = halo_finger;
  tm_seen = halo_ms(), tm_active = true;
  if (tm_ring) return;  // (the overlay has the finger)
  if (tm_page == TP_RUN && !tm_on) tm_open(TP_LIST);  // (stopped, ended)
  if (tm_page == TP_NEW) tm_dial_update();
  if (f.pressed && !f.owner) {
    tm_armed = -1, tm_long_done = false;
    for (int k = 0; k < TB_N && tm_armed < 0; k++) {  // the ×s first: they lie on their tiles
      const int b = k < TM_MAX ? TB_X0 + k : k < TB_X0 + TM_MAX ? k - TM_MAX : k;
      if (tm_hit(b, f.x0, f.y0)) tm_armed = b;
    }
    if (tm_armed < 0 && tm_edit && tm_page == TP_LIST) tm_edit = false;  // (a tap past the tiles: out of edit)
  }
  if (f.dragging) tm_armed = -1;
  // a long press on a tile: edit
  if (tm_page == TP_LIST && !tm_edit && f.down && !f.dragging && tm_armed >= TB_TILE0 && tm_armed < TB_TILE0 + TM_MAX &&
      halo_ms() - f.t0 > 550 && !tm_long_done) {
    tm_long_done = true, tm_edit = true, tm_armed = -1;
    halo_vibe(40, 70);
  }
  if (f.tap && tm_armed >= 0 && !tm_long_done) tm_action(tm_armed);
  if (!f.down) tm_armed = -1;
}
// The parts' boxes (the studio's editor picks and drags them by these): each part's items' boxes together, into its
// layer's run; a part not on this page — none
static void tm_parts_boxes() {
  if (!tm_scr) return;
  for (int q = 0; q < TPT_N; q++) tpt[q].box[0] = tpt[q].box[1] = 0, tpt[q].box[2] = tpt[q].box[3] = -1;
  for (int i = 0; i < tm_P.n; i++) {
    const int q = tm_P.part[i];
    const HaloItem &it = tm_P.it[i];
    if (q >= TPT_N || !it.shown || it.b[2] < it.b[0]) continue;
    float *b = tpt[q].box;
    if (b[2] < b[0]) memcpy(b, it.b, sizeof(it.b));
    else b[0] = fminf(b[0], it.b[0]), b[1] = fminf(b[1], it.b[1]), b[2] = fmaxf(b[2], it.b[2]), b[3] = fmaxf(b[3], it.b[3]);
  }
  for (int q = 0; q < TPT_N; q++) {
    const TmPart &p = tpt[q];
    if (p.layer < 0 || p.layer >= tm_scr->n) continue;
    FaceRun &R = tm_scr->run[p.layer];
    if (p.box[2] < p.box[0]) {
      R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
      continue;
    }
    memcpy(R.box, p.box, sizeof(p.box));
    R.ax = (p.box[0] + p.box[2]) * 0.5f, R.ay = (p.box[1] + p.box[3]) * 0.5f;
  }
}
static void timer_layout(const HaloView &view) {
  tm_v = view;
  tm_pool = &tm_P, tm_P.n = 0;
  for (int b = 0; b < TB_N; b++) tm_hb[b][2] = 0;
  const float in = tm_pin >= 0 ? 1 : halo_clamp01(tm_page_in.x);
  HaloView v = view;
  v.a *= in, v.s *= 0.96f + 0.04f * in;
#ifdef HAS_APPHEAD
  tm_v = v, tm_head_on = false;  // (the list's top line goes in with its page)
#endif
  // (the screen's own page: on the watch Time's up and Always On come over it — timer_over_layout)
  const int vw = tm_pin >= 0 ? tm_pin : tm_page == TP_NEW ? TV_NEW : tm_page == TP_RUN ? (tm_paused ? TV_PAUSED : TV_RUN)
                 : tm_edit ? TV_EDIT : TV_LIST;
  switch (vw) {
    case TV_LIST: case TV_EDIT: {
      const bool edit = vw == TV_EDIT;
      tm_layout_list(1, edit, tm_pin >= 0 ? (edit ? 1 : 0) : halo_clamp01(tm_edit_k.x));
      break;
    }
    case TV_NEW: tm_layout_new(1); break;
    case TV_UP: tm_layout_up(0.55f, 8); break;     // (the studio's still pages: the overlays in the screen's pool)
    case TV_ENDED: tm_layout_ended(); break;
    case TV_AOD: tm_layout_aod(1, false); break;
    default: tm_layout_run(1, vw == TV_PAUSED);
  }
  tm_part(TPT_NONE, 0, 0);
  const int used = tm_P.n;
  for (int i = used; i < TM_IT; i++) {
    HaloItem &it = tm_P.it[i];
    it.kind = HI_CIRCLE, it.x = TM_CX, it.y = TM_H / 2, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  for (int i = 0; i < TM_IT; i++) halo_view_commit(tm_P.it[i], v);
  tm_P.n = used;
  tm_parts_boxes();
#ifdef HAS_APPHEAD
  tm_v = view;
  if (!tm_head_on) ah_hide(tm_head, v);
#endif
}
static void timer_draw() {
  for (int i = 0; i < tm_P.n; i++) halo_item_draw(tm_P.it[i]);
#ifdef HAS_APPHEAD
  ah_draw(tm_head);
#endif
}
// The studio's still page p of screen S (Edit's copies of the engine, one a page: studio_api.h): its state, still
static void timer_pin_page(const FaceScreen &S, int p) {
  bool has = false;
  for (int i = 0; i < S.n && !has; i++) has = S.layers[i].kind == FL_TIMER && !S.layers[i].hidden;
  if (!has) return;
  const int pg = p < 0 ? 0 : p >= TV_N ? TV_N - 1 : p;
  if (pg != tm_pin) {
    tm_pin = (int8_t)pg;
    tm_edit = pg == TV_EDIT, halo_spring_set(tm_edit_k, tm_edit ? 1 : 0), halo_spring_set(tm_page_in, 1);
    tm_dial = tm_dial_m = 25;  // (New timer: 25 minutes on the dial)
    tm_fmt_hms(tm_ring_s, sizeof tm_ring_s, TM_DEMO_DUR_S);
    snprintf(tm_end_s, sizeof tm_end_s, "08:28");
    snprintf(tm_ended_len_s, sizeof tm_ended_len_s, TR(FL_TIMER, "%s TIMER", "ТАЙМЕР %s"), tm_ring_s);
  }
}

// ---------- Over everything on the watch: Time's up, Timer ended, Always On's own screen ----------
static int tm_ov_hit(float fx, float fy) {  // which button of the pair (-1 — none)
  for (int b = 0; b < TO_N; b++)
    if (tm_in(tm_ovb[b], fx, fy)) return b;
  return -1;
}
// Out of Always On's own screen by a touch — "depth" (web/mockups/watch206-aod-wake.html variant 4, the user's pick
// 14 Dec 2026; before it the face "shot out": one spring faded the timer and the black, grew the face 95 → 100 % and
// raised the panel all in ~0.3 s). Now the timer goes back into the glass (95 → 84 %, gone in 0.38 s) and the face comes
// towards it from 107 %, fading in as it settles (0.14 → 0.70 s). On our own clock from the way out's
// first frame: power.h's spring (the brightness, Always On's way, the sleep) is not touched — only what is seen
static uint32_t tm_wk_ms;                  // the way out's start (0 — none)
static float tm_wk_amb, tm_wk_t = -1;      // last frame's amb; seconds into the way out (-1 — none)
#define TM_WK_END 0.82f
static inline float tm_eo(float x) {  // ease-out (cubic)
  x = halo_clamp01(x);
  const float u = 1 - x;
  return 1 - u * u * u;
}
static inline float tm_wk_out() { return tm_eo(tm_wk_t * (1 / 0.38f)); }           // the timer: 0 → 1 gone
static inline float tm_wk_in() { return tm_eo((tm_wk_t - 0.14f) * (1 / 0.56f)); }  // the face: 0 → 1 there
// From PopkaWatch.ino's update, right after power_view (before halo_nav_update): the face's view along the way out
static void timer_wake_view(float amb, bool aod, const HaloView &view) {
  if (tm_wk_ms) {
    if (amb > tm_wk_amb + 0.001f || tm_ring || !tm_on) tm_wk_ms = 0;  // back to Always On, or Time's up: as before
  } else if (aod && tm_on && !tm_ring && tm_wk_amb > 0.999f && amb < tm_wk_amb) {
    tm_wk_ms = halo_ms() | 1;  // (left Always On's screen itself — not a way out caught halfway in)
  }
  tm_wk_amb = amb, tm_wk_t = -1;
  if (!tm_wk_ms) return;
  const int32_t d = (int32_t)(halo_ms() - tm_wk_ms);  // (signed: the start is marked "| 1" — up to 1 ms ahead)
  const float t = d > 0 ? d * 0.001f : 0;
  if (t >= TM_WK_END) {
    tm_wk_ms = 0;
    return;
  }
  tm_wk_t = t;
  HaloView v = view;
  const float in = tm_wk_in();
  v.s = 1.07f - 0.07f * in;
  // (the face fades in by its own view, not under a fading black: the black is drawn "on black" — its alpha is a dimmer
  // black, i.e. black to the last frame — that was the old way's "shot": the face came at once when it stopped)
  v.a = in;
  // (amb kept above zero till the end: the engine goes on putting the screens through this view — at zero it drops it)
  halo_nav_ambient(fmaxf(amb, 0.0001f), v, aod);
}

// From PopkaWatch.ino's update, after power_lock_layout: amb — power.h's spring (0 awake, 1 Always On), aod — it goes to
// Always On (not dark), view — the whole interface's view (5 % smaller, the burn-in shift)
static void timer_over_layout(float amb, bool aod, const HaloView &view) {
  tm_pool = &tm_OV, tm_OV.n = 0, tm_amb = amb;
  int full = -1;  // the black under Always On's screen: the whole screen, not shrunk with the view
  if (amb < 0.02f && tm_missed) tm_missed = false;  // (woken: the mark is seen)
  if (tm_ring && amb < 0.5f) {
    // the finger is the overlay's (nothing under it gets a tap)
    HaloFinger &f = halo_finger;
    if (f.pressed) tm_ov_armed = tm_ov_hit(f.x0, f.y0);
    if (f.dragging) tm_ov_armed = -1;
    if (f.tap && tm_ov_armed >= 0) {
      const int b = tm_ov_armed;
      tm_ov_armed = -1;
      if (b == TO_STOP) halo_vibe_stop(), tm_ring = 0;  // (stopped by hand: done, nothing more to show)
      else if (b == TO_PLUS) tm_start(60), tm_page = TP_RUN;
      else if (b == TO_RESTART) tm_start(tm_dur_s), tm_page = TP_RUN;
      else tm_ring = 0;
    }
    if (!f.down) tm_ov_armed = -1;
    f.owner = &tm_ov_owner, f.pressed = f.tap = f.released = f.drag_start = false;
    for (int b = 0; b < TO_N; b++) tm_ovb[b][2] = 0;
    tm_black(1);
    if (tm_ring == 1) tm_layout_up((halo_ms() - tm_ring_ms) / 1000.0f, (halo_ms() - tm_ring_ms) / 1000);
    else if (tm_ring == 2) tm_layout_ended();
  } else if (tm_ring == 2 && amb >= 0.5f) {
    tm_ring = 0, tm_missed = true;  // (unanswered, into Always On: a mark there)
  }
  const float k = aod ? halo_clamp01(amb) : 0;
  int deep = TM_OV_IT;  // the way out: from here the timer's parts, in their own view (back into the glass)
  HaloView dv = view;
  if (tm_wk_t >= 0 && !tm_ring && tm_on) {
    const float o = tm_wk_out();
    deep = tm_OV.n;
    dv.s = 0.95f - 0.11f * o, dv.a = 1;
    if (o < 0.995f) tm_layout_aod(1 - o, tm_paused);
  } else if (k > 0.01f && !tm_ring && tm_on) {
    full = tm_OV.n;
    tm_black(k);
    tm_layout_aod(k, tm_paused);
  } else if (k > 0.01f && !tm_ring && tm_missed) {  // ended unanswered: a small mark over the face (not a part)
    tm_part(TPT_NONE, 0, 0);
    snprintf(tm_aod_s, sizeof tm_aod_s, TR(FL_TIMER, "ended %s", "истёк %s"), tm_end_s);
    const float y = TM_H - 42;
    tm_text(gl_tm_ic30, TM_IC_HG, tm_mid_ic30, TM_CX - 96, y, TM_ACC, k, &halo_black, 0.68f);
    tm_text(gl_tm_t24, tm_aod_s, tm_mid_t24, TM_CX - 80, y, TM_ACC, k, &halo_black, 0.92f, 0);
  }
  tm_part(TPT_NONE, 0, 0);
  const int used = tm_OV.n;
  for (int i = used; i < TM_OV_IT; i++) {
    HaloItem &it = tm_OV.it[i];
    it.kind = HI_CIRCLE, it.x = TM_CX, it.y = TM_H / 2, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  const HaloView none;
  for (int i = deep; i < used; i++)  // (the way out: the face shows through — blended, not "on black": a dim digit there
    tm_OV.it[i].on_black = false, tm_OV.it[i].on = nullptr;  // is a dark one, its shape cut out of the face)
  for (int i = 0; i < TM_OV_IT; i++)
    halo_view_commit(tm_OV.it[i], tm_ring || i == full ? none : i >= deep && i < used ? dv : view);
  tm_OV.n = used;
  tm_pool = &tm_P;
}
static void timer_over_draw() {
  for (int i = 0; i < tm_OV.n; i++) halo_item_draw(tm_OV.it[i]);
}
