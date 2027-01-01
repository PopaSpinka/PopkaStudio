// theme.h — Theme (System → Theme, 9 Dec 2026, the user after the Dock: "let the whole interface be repainted like
// that — a function; a colour and its brightness, on by a schedule (6 pm – 6 am, the days), a button in the quick
// settings, a screen in Settings › Display"). One colour for everything on the screen.
//
// How, cheaply: nothing in the layers or in lib/Halo knows about it. The sketch's draw() runs for each core's part of
// each band; when it has drawn, theme_paint() goes over that part's pixels once — a black pixel is skipped (two at a
// time), any other becomes the theme's colour at that pixel's own brightness (its brightest channel, 64 steps: a table
// of 64 colours, 128 bytes). Off — one test a band. So pictures, icons, every layer and every screen follow, and the
// smoothed edges stay smooth. The theme's Brightness is in the table (the colour itself dimmer), not the panel's: the
// panel, Always On and the sleep are not touched.
//
// The schedule: every day's (or the picked days') window From – To; at its start the theme turns on, at its end off.
// Between the two the button and the switch change it by hand, till the next start or end. Looked at once a second in
// update() — while the board draws anyway; asleep it is looked at with the minute's frame. No timers, no wake-ups.
//
// The editor's values start it (FN_THEME_*: layers.h); what is changed on the watch — the switch, the schedule — is
// kept in flash (NVS "theme") till a Load with other editor values.
// Commands: theme, theme on|off, theme RRGGBB, theme N (brightness, %), theme sched on|off, theme from H, theme to H,
// theme days MASK (bit 0 — Sunday).
#pragma once
#ifndef FN_THEME
#define FN_THEME 0
#endif
#if FN_THEME || defined(__EMSCRIPTEN__)
#define HAS_THEME 1
#ifndef FN_THEME_COLOR
#define FN_THEME_COLOR 0xFF453A
#define FN_THEME_BRIGHT 100
#define FN_THEME_SCHED 0
#define FN_THEME_FROM 1080
#define FN_THEME_TO 360
#define FN_THEME_DAYS 127
#endif
#ifndef __EMSCRIPTEN__
#include <Preferences.h>
#endif

enum { TH_ON = 40, TH_SCHED, TH_FROM, TH_TO, TH_DAYS };  // (the sheet's keys: themeset.h; after aodset.h's AO_*)
static volatile bool th_on;
static volatile uint32_t th_color = FN_THEME_COLOR;
static volatile int th_bright = FN_THEME_BRIGHT, th_sched = FN_THEME_SCHED, th_from = FN_THEME_FROM, th_to = FN_THEME_TO,
                    th_days = FN_THEME_DAYS;
static uint16_t th_lut[64];  // a pixel's brightest channel (of 63) -> the theme's colour that bright, in the panel's order
static int th_was_in = -1;   // inside the schedule's window at the last look (-1 — not looked yet)
static bool th_dirty;
static uint32_t th_changed_ms;
// The frames run from halo_begin on, theme_build comes after it: till then nothing here is looked at. Before (9 Dec
// 2026): the first frame's tick found the editor's schedule, turned the theme on with the table still empty — every
// pixel painted black — and theme_build then took the watch's own "off" from flash without asking for the screen
// again: after a start in the evening the panel kept that black frame, only what changed by itself came back (the
// clock, the face's blinking glyphs) till a tap
static volatile bool th_ready;

static void th_make() {
  const uint32_t c = th_color;
  const int k = constrain((int)th_bright, 5, 100);
  for (int m = 0; m < 64; m++) {
    const int s = m * k * 256 / (63 * 100);  // 0..256
    th_lut[m] = halo_565(halo_dim(c, s > 256 ? 256 : s));
  }
  if (!th_lut[63]) th_lut[63] = halo_565(0x080000);
}
static void theme_set(bool on, bool keep = true) {
  if (on == th_on) return;
  th_on = on;
  halo_damage_all();
  if (keep) th_dirty = true, th_changed_ms = halo_ms();
  LOG("theme: %s\n", on ? "on" : "off");
}

// One pixel: the table's colour at its brightest channel (black stays black: th_lut[0])
static inline __attribute__((always_inline)) uint16_t th_px(uint32_t c) {
  const uint32_t v = HALO_PX((uint16_t)c);
  uint32_t r = v >> 11, g = (v >> 5) & 63, b = v & 31;
  r = r << 1 | r >> 4, b = b << 1 | b >> 4;
  const uint32_t m = r > g ? (r > b ? r : b) : (g > b ? g : b);
  return th_lut[m];
}
static inline __attribute__((always_inline)) uint32_t th_two(uint32_t w) {
  return th_px(w & 0xFFFF) | (uint32_t)th_px(w >> 16) << 16;
}
typedef uint32_t __attribute__((may_alias)) th_u32;
// draw()'s last step, on each core for its own part of the band. Two pixels a look: most of a watch's screen is black,
// and most of the rest is fills — a colour's pattern comes back every 4 pixels (halo_draw.cpp), so what the last two
// words became is remembered, one for the even words and one for the odd (1 Jan 2027: a fill 20.8 → 5.7 cycles a pixel on
// the S3, a picture 24.7 → 22.3, black as it was)
static void theme_paint() {
  if (!th_on) return;
  const int n = hb.x1 - hb.x0 + 1;
  uint32_t in0 = 0, in1 = 0, out0 = 0, out1 = 0;
  for (int r = 0; r < hb.rows; r++) {
    uint16_t *p = hb.buf + r * hb.w + (hb.x0 - hb.bx), *const e = p + n;
    if (((uintptr_t)p & 2) && p < e) *p = th_px(*p), p++;
    th_u32 *w = (th_u32 *)p;
    for (; (uint16_t *)(w + 2) <= e; w += 2) {
      const uint32_t a = w[0], b = w[1];
      if (!(a | b)) continue;
      // (asm: a branch must stay a branch — the compiler made both colours every time and picked after: slower than before)
      if (a != in0) { asm volatile(""); in0 = a, out0 = th_two(a); }
      if (b != in1) { asm volatile(""); in1 = b, out1 = th_two(b); }
      w[0] = out0, w[1] = out1;
    }
    p = (uint16_t *)w;
    for (; p < e; p++) *p = th_px(*p);
  }
}

static bool th_in(const struct tm &t) {  // inside the window now (a window over midnight belongs to the day it began)
  const int m = t.tm_hour * 60 + t.tm_min, from = th_from, to = th_to, days = th_days;
  const bool today = days >> (t.tm_wday % 7) & 1, yesterday = days >> ((t.tm_wday + 6) % 7) & 1;
  if (from == to) return today;
  if (from < to) return today && m >= from && m < to;
  return (today && m >= from) || (yesterday && m < to);
}
static void theme_tick() {  // update(): once a second, and at once after a wake-up (halo_ms stands still in sleep)
  static uint32_t at;
  if (!th_ready) return;
  const uint32_t ms = halo_ms();
  if (at && ms - at < 1000 && !halo_woke()) return;
  at = ms ? ms : 1;
  if (!th_sched) return (void)(th_was_in = -1);
  const time_t now = time(nullptr);
  if (now < 1735689600) return;  // (the clock is not set yet)
  struct tm t;
  localtime_r(&now, &t);
  const int in = th_in(t);
  if (in == th_was_in) return;
  th_was_in = in;
  theme_set(in, false);  // (the schedule's own turn: nothing to keep — the next start finds it again)
}

static int theme_get(int k) {
  switch (k) {
    case TH_ON: return th_on;
    case TH_SCHED: return th_sched;
    case TH_FROM: return th_from / 60;
    case TH_TO: return th_to / 60;
    case TH_DAYS: return th_days;
  }
  return 0;
}
static void theme_change(int k, int v) {  // the watch's own: the sheet, the shade's button
  switch (k) {
    case TH_ON: theme_set(v != 0); break;
    case TH_SCHED: th_sched = v != 0, th_was_in = -1; break;  // (on: the window is looked at afresh — inside it, on at once)
    case TH_FROM: th_from = constrain(v, 0, 23) * 60, th_was_in = -1; break;
    case TH_TO: th_to = constrain(v, 0, 23) * 60, th_was_in = -1; break;
    case TH_DAYS: th_days = v & 127 ? v & 127 : 127, th_was_in = -1; break;
  }
  th_dirty = true, th_changed_ms = halo_ms();
}
static inline void theme_toggle() { theme_change(TH_ON, !th_on); }  // (the quick settings' button)

#ifndef __EMSCRIPTEN__
static uint32_t th_stamp() {  // the editor's values (another Load with other ones — they win again)
  uint32_t h = 2166136261u;
  const int ed[] = {FN_THEME_SCHED, FN_THEME_FROM, FN_THEME_TO, FN_THEME_DAYS};
  for (int x : ed) h = (h ^ (uint32_t)x) * 16777619u;
  return h ? h : 1;
}
static void theme_poll() {  // loop(): flash 0.8 s after the last change
  if (!th_dirty || millis() - th_changed_ms < 800) return;
  th_dirty = false;
  Preferences p;
  if (!p.begin("theme", false)) return;
  p.putUInt("def", th_stamp()), p.putUChar("on", th_on), p.putUChar("sched", th_sched), p.putUShort("from", th_from);
  p.putUShort("to", th_to), p.putUChar("days", th_days);
  p.end();
}
#else
static void theme_poll() {}
#endif
static void theme_build() {  // setup(), after halo_begin
  bool on = false;
#ifndef __EMSCRIPTEN__
  Preferences p;
  if (p.begin("theme", true)) {
    if (p.getUInt("def", 0) == th_stamp()) {
      th_sched = p.getUChar("sched", th_sched), th_from = p.getUShort("from", th_from), th_to = p.getUShort("to", th_to);
      th_days = p.getUChar("days", th_days), on = p.getUChar("on", 0);
    }
    p.end();
  }
#endif
  th_make();  // (the table first: a frame may be drawn at any moment)
  th_on = on;
  if (on) halo_damage_all();
  th_ready = true;
  halo_command("theme", [](const char *a) {
    while (*a == ' ') a++;
    if (!strncmp(a, "on", 2)) theme_change(TH_ON, 1);
    else if (!strncmp(a, "off", 3)) theme_change(TH_ON, 0);
    else if (!strncmp(a, "sched", 5)) theme_change(TH_SCHED, !strstr(a, "off"));
    else if (!strncmp(a, "from", 4)) theme_change(TH_FROM, atoi(a + 4));
    else if (!strncmp(a, "to", 2)) theme_change(TH_TO, atoi(a + 2));
    else if (!strncmp(a, "days", 4)) theme_change(TH_DAYS, atoi(a + 4));
    else if (strlen(a) == 6) th_color = strtoul(a, nullptr, 16) & 0xFFFFFF, th_make(), halo_damage_all();
    else if (*a) th_bright = constrain(atoi(a), 5, 100), th_make(), halo_damage_all();
    LOG("theme: %s, colour %06X at %d%%; schedule %s, %02d:%02d - %02d:%02d, days %d (now %s)\n", th_on ? "on" : "off",
        (unsigned)th_color, (int)th_bright, th_sched ? "on" : "off", th_from / 60, th_from % 60, th_to / 60, th_to % 60, (int)th_days,
        th_was_in < 0 ? "not looked" : th_was_in ? "inside" : "outside");
  });
}
#else
#define HAS_THEME 0
#endif
