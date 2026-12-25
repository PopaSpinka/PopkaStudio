// settings.h — HaloWatch's Settings sections as PopkaStudio layers, one to one (projects/HaloWatch: display.h,
// battery.h): Display (FL_DISPLAY) — the screen's brightness, WearKit's slider, kept in flash; Battery (FL_BATTERY) —
// the level from the power chip, what is going on, how long it lasts (redrawn for the round screen: a line along the
// bezel, words along the arc). Each fills its screen; the editor puts it on a screen of its own behind a gallery card
// (Gallery → Display / Battery).
//
// Display: as on HaloWatch, without its lock — PopkaStudio's lock is a button action (power.h, Lock). The slider sets
// the awake brightness (pw_awake_level: power.h leads it to Always On and dark along its spring); its hint says what
// BOOT does (the editor's Buttons). Battery: halo_battery() every 2 s; when USB came or went and the percent then, a
// slot per 30 min of history — in NVS ("battery"/"hist", "plug"), written from loop() (settings_poll); the forecast —
// by the pace since then. The editor's page shows a made-up state (battery_demo; on the board — the command batdemo).
// Only in a firmware with that layer (FN_DISPLAY, FN_BATTERY — layers.h); the editor's page has both.
// Included from face.h after gallery.h and wxscreen.h (gl_* fonts and helpers, Press).
#include <Preferences.h>

#if defined(__EMSCRIPTEN__) || (defined(FN_DISPLAY) && FN_DISPLAY)
#define HAS_DISPLAY 1
#else
#define HAS_DISPLAY 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_BATTERY) && FN_BATTERY)
#define HAS_BATTERY 1
#else
#define HAS_BATTERY 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_MUSIC) && FN_MUSIC)  // HaloWatch's Music: the player (player.h, music.h)
#define HAS_MUSIC 1
#else
#define HAS_MUSIC 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_RECORDER) && FN_RECORDER)  // the Recorder (recorder.h)
#define HAS_RECORDER 1
#else
#define HAS_RECORDER 0
#endif
// Pomodoro (pomodoro.h; a rectangle's screen — pomodoro_rect.h): every board's, in a firmware with it and in the page
// (its fonts: studio.py ROUND_APP_FONTS, RECT_APP_FONTS, COMPACT_APP_FONTS — the page's engine builds them too)
#if defined(__EMSCRIPTEN__) || (defined(FN_POMODORO) && FN_POMODORO)
#define HAS_POMODORO 1
#else
#define HAS_POMODORO 0
#endif
// Timer (timer.h): the 2.06's (a watch's: its fonts are studio.py WATCH_APP_FONTS), in a firmware with it and in a
// watch's page
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH)) && (defined(__EMSCRIPTEN__) || (defined(FN_TIMER) && FN_TIMER))
#define HAS_TIMER 1
#else
#define HAS_TIMER 0
#endif
// Phone (phone.h): pairing with the phone app — the boards that talk to it (wxble.h: the 2.06, the round 1.75C / 1.75G),
// in a firmware with its layer and in their pages (its fonts: studio.py PHONE_FONTS); without System → App its Pair
// finds nobody (wxble.h's stubs)
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH) || defined(HALO_ROUND)) \
    && (defined(__EMSCRIPTEN__) || (defined(FN_PHONE) && FN_PHONE))
#define HAS_PHONE 1
#else
#define HAS_PHONE 0
#endif
// Watch (wlink.h): the room receiver's watch — the square 4B's, in a firmware with its layer and the receiver, and in
// its page (its fonts: studio.py WLINK_FONTS; the page runs a made-up air)
#if defined(HALO_SQUARE) && (defined(__EMSCRIPTEN__) || (defined(FN_WLINK) && FN_WLINK && defined(FN_RECEIVER) && FN_RECEIVER))
#define HAS_WLINK 1
#else
#define HAS_WLINK 0
#endif
// Always On's settings on the watch (aodset.h): the 2.06's, held tall and wide, in a firmware with its layer
// Theme's screen on the watch (themeset.h): the 2.06's, in a firmware with Theme and its layer; it is drawn with Always
// On's pills and chips — aodset.h comes with it
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH)) && HAS_THEME && (defined(__EMSCRIPTEN__) || (defined(FN_THEMESET) && FN_THEMESET))
#define HAS_THEMESET 1
#else
#define HAS_THEMESET 0
#endif
// Settings › Update (updset.h): the 2.06's, in a firmware that has the updater (FN_UPDATER) and this layer
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH)) && (defined(__EMSCRIPTEN__) || (defined(FN_UPDSET) && FN_UPDSET && defined(FN_UPDATER) && FN_UPDATER))
#define HAS_UPDSET 1
#else
#define HAS_UPDSET 0
#endif
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH)) && (defined(__EMSCRIPTEN__) || (defined(FN_AODSET) && FN_AODSET) || HAS_THEMESET)
#define HAS_AODSET 1
#else
#define HAS_AODSET 0
#endif
// Vacuum (vacuum.h): the 2.06's, wide and upright, the round boards' (1.75C / 1.75G) and the square ones' (the 4B; 3 Dec
// 2026), in a firmware with it and in its page (its fonts: studio.py WATCH_APP_FONTS, ROUND_APP_FONTS, SQUARE_APP_FONTS —
// only the watch's, the round one's and the square's engines build them)
#if (defined(HALO_WATCH_WIDE) || defined(HALO_WATCH) || defined(HALO_ROUND) || defined(HALO_SQUARE)) && (defined(__EMSCRIPTEN__) || (defined(FN_VACUUM) && FN_VACUUM))
#define HAS_VACUUM 1
#else
#define HAS_VACUUM 0
#endif

// The Radio (radio.h; a rectangle's screen — radio_rect.h): in a firmware with it and in the page
#if defined(__EMSCRIPTEN__) || (defined(FN_RADIO) && FN_RADIO)
#define HAS_RADIO 1
#else
#define HAS_RADIO 0
#endif

// The Video app (video.h): only the 7″ board has it (its JPEG decoder, its card slot) — in a firmware with it and in
// that board's page. A small rectangle (HALO_COMPACT) is a rectangle too, but not that one; nor the 7″ board held tall
// (HALO_P4_TALL: a video picture is the panel's way up)
#if !defined(HALO_ROUND) && !defined(HALO_COMPACT) && !defined(HALO_P4_TALL) && (defined(__EMSCRIPTEN__) || (defined(FN_VIDEO) && FN_VIDEO))
#define HAS_VIDEO 1
#else
#define HAS_VIDEO 0
#endif

#define ST_CARD_HI 0x2E3034  // HaloWatch's CARD_HI (surfaceContainerHigh)
// About and Power (device.h, included after this): what runs every frame, from loop(), at start; About wants the
// microphones (the Recorder's too: the one who still wants them keeps them on)
static void dev_build();
static void dev_tick(float dt);
static void dev_poll();
static volatile bool dv_mic_want;
static int pw_awake_level = 180;  // the panel awake (power.h): Display's slider, else HaloWatch's default (step 7)
static int pw_boot_fn();          // what BOOT does (power.h): Display's hint
#ifndef HALO_ROUND
static const FaceLayer *dp_link;  // the Display layer laid out now: where its row About goes (settings_rect.h)
#endif

// ---------- Display ----------
#if HAS_DISPLAY
#ifdef HALO_ROUND
#define DP_STEPS 8
#define DP_DEFAULT 7  // = 180, the brightness before this screen existed
// Panel brightness (command 0x51) for each step: roughly even steps for the eye (it sees brightness about as a
// logarithm). The lowest must stay visible
static const uint8_t DP_LEVEL[DP_STEPS + 1] = {24, 34, 48, 66, 90, 118, 150, 180, 255};
#elif defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
#define DP_STEPS 8     // a rectangular watch: the round watch's panel and steps (settings_rect.h: direction B)
#define DP_DEFAULT 7
static const uint8_t DP_LEVEL[DP_STEPS + 1] = {24, 34, 48, 66, 90, 118, 150, 180, 255};
extern const HaloFont gl_r_n72, gl_r_t44, gl_r_t32, gl_r_ic36;
#elif defined(HALO_SQUARE)
#define DP_STEPS 8     // the square's "−", eight steps, "+" (settings_rect.h: variant 5C, the round board's control)
#define DP_DEFAULT 6   // 75 %
static const uint8_t DP_LEVEL[DP_STEPS + 1] = {10, 15, 22, 34, 51, 77, 115, 172, 255};  // the backlight: even for the eye
extern const HaloFont gl_r_n72, gl_r_t44, gl_r_t32, gl_r_ic36;
#else
#define DP_STEPS 20    // a backlight: 5 % a step (settings_rect.h)
#define DP_DEFAULT 14  // 70 %
// The level for the backlight's PWM: even for the eye, the lowest still visible
static const uint8_t DP_LEVEL[DP_STEPS + 1] = {10, 11, 13, 15, 18, 22, 27, 33, 40, 48, 58, 69, 81, 95, 110, 127, 146, 167, 190, 221, 255};
extern const HaloFont gl_r_n72, gl_r_t44, gl_r_t32, gl_r_ic36;
#endif
#define DP_W HALO_SZ(410.0f)  // the pill: 205 dp x 52 dp
#define DP_H HALO_SZ(104.0f)
#define DP_BTN HALO_SZ(96.0f)  // "−" and "+" zones
#define DP_HEAD_Y HALO_SZ(96.0f)
#define DP_LABEL_Y HALO_SZ(166.0f)
#define DP_SL_Y HALO_SZ(240.0f)
#define DP_HINT_Y HALO_SZ(334.0f)
#define DP_PRIMARY 0xA8C7FA  // Wear OS 6 dark scheme
#define DP_ON_PRIMARY 0x0B2A5C
#define DP_OUTLINE 0x8E9099
#define DP_TRACK 0x45474D    // the empty bar; a pressed "−"/"+"

static volatile int dp_value = DP_DEFAULT;  // 0..DP_STEPS; settings_poll saves it (from loop())
static float dp_shown = DP_DEFAULT, dp_from = DP_DEFAULT, dp_t = 9;  // in steps; the 150 ms catch-up
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE) || defined(HALO_ROUND)
// The watch's shade (the 2.06; the round boards since 2 Dec 2026) sets the brightness between the steps too: its Fill,
// Column and Arc sliders run smooth (26 Nov 2026, the user: "it changes in jerks, 10 at a time"), Segments — by the steps. dp_fine — that place in steps (−1 — none:
// the step dp_value, the nearest one, for Settings' screen and the flash's "bright"); saved as "brightf". A step set
// anywhere (Settings, the shade's Segments, "−"/"+") drops it
#define DP_FINE 1
static volatile float dp_fine = -1;
static float dp_fine_saved = -2, dp_fine_seen = -2;
static uint32_t dp_fine_at;
#endif
static HaloEase EASE_SHARP;
static Press dp_press[2];  // "−", "+"
static int dp_armed;       // the finger came down on: −1 — "−", 1 — "+", 2 — the bar, 0 — nothing
static uint32_t dp_hold_at;
static float dp_mid_head, dp_mid_label, dp_mid_hint, dp_mid_icon;
static HaloItem dp_head, dp_label, dp_hint, dp_pill, dp_track, dp_fill, dp_dot[DP_STEPS - 1];
static HaloItem dp_circle[2], dp_icon[2];
static Preferences dp_prefs;
static int dp_saved = -1, dp_seen = -1;  // the brightness in flash; the last one seen and when it changed
static uint32_t dp_changed_at;

static uint8_t dp_level(float steps) {  // between the table's steps — linearly
  const float s = halo_clamp01(steps / DP_STEPS) * DP_STEPS;
  const int i = min((int)s, DP_STEPS - 1);
  return (uint8_t)lroundf(DP_LEVEL[i] + (DP_LEVEL[i + 1] - DP_LEVEL[i]) * (s - i));
}

#ifdef HALO_ROUND
static const char *dp_hint_text() {  // what BOOT does (the editor's Buttons): 1 — screen off, 2 — lock, 3 — Always On
  switch (pw_boot_fn()) {
    case 1: return TR(FL_DISPLAY, "Press BOOT to turn the screen off", "BOOT — выключить экран");
    case 2: return TR(FL_DISPLAY, "Press BOOT to lock", "BOOT — блокировка");
    case 3: return TR(FL_DISPLAY, "Press BOOT for Always On", "BOOT — Всегда вкл");
  }
  return "";
}

static void display_build() {
  dp_mid_head = halo_text_mid(gl_title, "Display");
  dp_mid_label = halo_text_mid(gl_t20, "Brightness");
  dp_mid_hint = halo_text_mid(gl_t20, "Press BOOT to turn the screen off");
  dp_mid_icon = halo_text_mid(gl_ic32, "");
  halo_ease_make(EASE_SHARP, 0, 0, 0, 1);
}
#endif

static void dp_set(int v) {
  v = constrain(v, 0, DP_STEPS);
#ifdef DP_FINE
  if (dp_fine >= 0) return (void)(dp_from = dp_shown, dp_t = 0, dp_fine = -1, dp_value = v);  // (from between the steps)
#endif
  if (v == dp_value) return;
  dp_from = dp_shown, dp_t = 0, dp_value = v;
}
#ifdef DP_FINE
static void dp_set_fine(float s) {  // a place between the steps (0..DP_STEPS): the brightness glides to it
  s = halo_clamp01(s * (1.0f / DP_STEPS)) * DP_STEPS;
  if (s == dp_fine) return;
  dp_from = dp_shown, dp_t = 0, dp_fine = s, dp_value = (int)(s + 0.5f);
}
// The watch's Display bar moved as today's devices do (26 Nov 2026, the user's ask — it jumped to the finger): a touch
// alone changes nothing; a drag along it moves the brightness from where it stood as far as the finger goes (len px —
// the whole bar), smooth; past an end and back — at once. pos — the finger along the bar, every frame it is on it
// It moves once the finger has gone 3 px along it (and not more across: the finger's 10 px slop was felt as a lag) — from
// the touch's own place. pos0, across — the touch's place along it, the finger's way across since the touch
static float dp_rel_last;
static bool dp_rel_go;
static void dp_rel(bool pressed, float pos, float pos0, float across, float len) {
  if (pressed) dp_rel_go = false;
  if (!dp_rel_go && fabsf(pos - pos0) >= 3 && fabsf(pos - pos0) >= fabsf(across)) dp_rel_go = true, dp_rel_last = pos0;
  if (dp_rel_go) dp_set_fine((dp_fine >= 0 ? (float)dp_fine : (float)dp_value) + (pos - dp_rel_last) * DP_STEPS / len);
  dp_rel_last = pos;
}
#endif

static void display_enter() {
  dp_armed = 0;
  for (auto &p : dp_press) halo_spring_set(p.s, 0), p.going_down = false;
}

#ifdef HALO_ROUND
static void display_update(float dt) {
  HaloFinger &f = halo_finger;
  const float x0 = CX - DP_W / 2, x1 = CX + DP_W / 2, bx = x0 + DP_BTN, bw = DP_W - 2 * DP_BTN;
  const bool on_pill = fabsf(f.y0 - DP_SL_Y) < DP_H / 2 && f.x0 > x0 && f.x0 < x1;
  if (f.pressed) {
    dp_armed = !on_pill || f.owner ? 0 : f.x0 < bx ? -1 : f.x0 > bx + bw ? 1 : 2;
    dp_hold_at = halo_ms() + 500;
  }
  if (dp_armed == 2 && f.down && (!f.dragging || f.horiz) && halo_finger_claim(&dp_armed))  // the bar: by position
    dp_set((int)lroundf(halo_clamp01((f.x - bx) / bw) * DP_STEPS));
  if ((dp_armed == -1 || dp_armed == 1) && f.dragging) dp_armed = 0;  // moved — a swipe, not a press
  if ((dp_armed == -1 || dp_armed == 1) && f.tap) dp_set(dp_value + dp_armed);
  if ((dp_armed == -1 || dp_armed == 1) && f.down && (int32_t)(halo_ms() - dp_hold_at) >= 0)  // held: a repeat
    dp_set(dp_value + dp_armed), dp_hold_at = halo_ms() + 60;
  press_update(dp_press[0], dp_armed == -1 && f.down, dt);
  press_update(dp_press[1], dp_armed == 1 && f.down, dt);
  if (!f.down) dp_armed = 0;
}

static void display_layout(const HaloView &v) {
  gl_text_mid(dp_head, gl_title, TR(FL_DISPLAY, "Display", "Экран"), dp_mid_head, CX, DP_HEAD_Y, 1, GL_TEXT, 1, &halo_black);
  gl_text_mid(dp_label, gl_t20, TR(FL_DISPLAY, "Brightness", "Яркость"), dp_mid_label, CX, DP_LABEL_Y, 1, GL_DIM, 1, &halo_black);
  const char *hint = dp_hint_text();
  gl_text_mid(dp_hint, gl_t20, hint, dp_mid_hint, CX, DP_HINT_Y, 1, GL_DIM, *hint ? 1 : 0, &halo_black);
  dp_head.on_black = dp_label.on_black = dp_hint.on_black = true;
  halo_view_commit(dp_head, v), halo_view_commit(dp_label, v), halo_view_commit(dp_hint, v);
  // The pill and the pressed buttons' circles under the icons
  dp_pill.kind = HI_RRECT, dp_pill.x = CX, dp_pill.y = DP_SL_Y, dp_pill.w = DP_W, dp_pill.h = DP_H, dp_pill.r = DP_H / 2;
  dp_pill.scale = 1, dp_pill.alpha = 1, dp_pill.color = ST_CARD_HI, dp_pill.on_black = true;
  halo_view_commit(dp_pill, v);
  for (int i = 0; i < 2; i++) {
    const float p = halo_clamp01(dp_press[i].s.x), cx = i ? CX + DP_W / 2 - DP_BTN / 2 : CX - DP_W / 2 + DP_BTN / 2;
    HaloItem &c = dp_circle[i];
    c.kind = HI_CIRCLE, c.x = cx, c.y = DP_SL_Y, c.r = 40 * p, c.scale = 1, c.color = DP_TRACK, c.on_black = false;
    c.alpha = p > 0.01f ? 1 : 0;
    halo_view_commit(c, v);
    gl_text_mid(dp_icon[i], gl_ic32, i ? "" : "", dp_mid_icon, cx, DP_SL_Y, 1, GL_TEXT, 1, nullptr);
    halo_view_commit(dp_icon[i], v);
  }
  // The bar: the empty part thin (4 dp), the filled one thick (12 dp), round ends; dots between the steps
  const float bx = CX - DP_W / 2 + DP_BTN, bw = DP_W - 2 * DP_BTN, r = halo_clamp01(dp_shown / DP_STEPS), filled = bw * r;
  dp_track.kind = HI_RRECT, dp_track.x = bx + bw / 2, dp_track.y = DP_SL_Y, dp_track.w = bw, dp_track.h = 8, dp_track.r = 4;
  dp_track.scale = 1, dp_track.alpha = 1, dp_track.color = DP_TRACK, dp_track.on_black = false;
  dp_fill.kind = HI_RRECT, dp_fill.x = bx + filled / 2, dp_fill.y = DP_SL_Y, dp_fill.w = filled, dp_fill.h = 24, dp_fill.r = 12;
  dp_fill.scale = 1, dp_fill.alpha = filled > 1 ? 1 : 0, dp_fill.color = DP_PRIMARY, dp_fill.on_black = false;
  halo_view_commit(dp_track, v), halo_view_commit(dp_fill, v);
  for (int i = 1; i < DP_STEPS; i++) {  // at the filled part's round end — no dot: the end itself marks the step
    HaloItem &d = dp_dot[i - 1];
    d.kind = HI_CIRCLE, d.x = bx + i * (bw + 8) / DP_STEPS - 4, d.y = DP_SL_Y, d.r = 4, d.scale = 1;
    d.alpha = halo_clamp01((fabsf(d.x - (bx + filled)) - 6) / 6);
    d.color = d.x < bx + filled ? DP_ON_PRIMARY : DP_OUTLINE, d.on_black = false;
    halo_view_commit(d, v);
  }
}

static void display_draw() {
  halo_item_draw(dp_head), halo_item_draw(dp_label), halo_item_draw(dp_hint);
  halo_item_draw(dp_pill);
  for (int i = 0; i < 2; i++) halo_item_draw(dp_circle[i]), halo_item_draw(dp_icon[i]);
  halo_item_draw(dp_track), halo_item_draw(dp_fill);
  for (auto &d : dp_dot) halo_item_draw(d);
}
#else
#include "settings_rect.h"  // this screen's own places: Settings, variant L3
#endif

// Every frame: the 150 ms catch-up — the brightness glides along it (power.h sends it to the panel)
static void display_tick(float dt) {
  dp_t = fminf(dp_t + dt, 9);
#ifdef DP_FINE
  const float to = dp_fine >= 0 ? (float)dp_fine : (float)dp_value;
#else
  const float to = dp_value;
#endif
  dp_shown = dp_from + (to - dp_from) * halo_ease(EASE_SHARP, dp_t / 0.15f);
  pw_awake_level = dp_level(dp_shown);
}
#endif

// ---------- Battery ----------
// A round screen (the editor's mockup: variant 7's middle in variant 9's frame): the level as a thin line along the
// bezel; along the arc at the top — what is going on and the time, at the bottom — for how long; in the middle — the
// percent, how long it lasts (or till full) and what it cost since the plug.
#if HAS_BATTERY
#define BH_N 48       // slots: 24 h
#define BH_SLOT 1800  // s per slot
struct BattHistory {   // (as HaloWatch's battery.h: the same NVS key, either firmware reads it)
  uint32_t last;       // the newest slot: unix time / BH_SLOT (0 — none yet)
  uint32_t unplug;     // when USB was unplugged, unix time (0 — on USB or unknown)
  uint8_t unplug_pct;  // the percent then
  uint8_t v[BH_N];     // a ring by slot % BH_N: bits 0..6 — the percent, bit 7 — on USB at some point; 0xFF — no data
};
struct BattPlug {      // ("battery"/"plug": PopkaStudio's own)
  uint32_t at;         // when USB was plugged in, unix time (0 — on battery or unknown)
  uint8_t pct;         // the percent then
};
static BattHistory bh;
static BattPlug bp;
static Preferences bh_prefs;
static bool bh_known, bh_was_usb;

// Made-up states (the command batdemo [battery|charging|low|full|off]; the editor's page — battery): the chip's
// reading, since when on battery or USB, the percent then
struct BattDemo {
  const char *name;
  HaloBattery b;
  uint32_t ago;
  uint8_t from;
};
static const BattDemo BT_DEMO[] = {
    {"battery", {true, true, false, false, 72, 3980}, 3 * 3600 + 20 * 60, 100},
    {"charging", {true, true, true, true, 45, 4050}, 40 * 60, 15},
    {"low", {true, true, false, false, 14, 3620}, 9 * 3600 + 50 * 60, 100},
    {"full", {true, true, true, false, 100, 4180}, 2 * 3600 + 5 * 60, 40},
};
#define BT_DEMO_N (int)(sizeof(BT_DEMO) / sizeof(BT_DEMO[0]))
static int bt_demo = -1;          // the made-up state on show; -1 — the real battery
static volatile int bt_ask = -2;  // batdemo's: -1 — off, 0.. — a state, -2 — nothing asked

static void battery_read() {
  if (bh_prefs.getBytes("hist", &bh, sizeof(bh)) != sizeof(bh)) memset(&bh, 0, sizeof(bh)), memset(bh.v, 0xFF, BH_N);
  if (bh_prefs.getBytes("plug", &bp, sizeof(bp)) != sizeof(bp)) memset(&bp, 0, sizeof(bp));
}

static void battery_demo(int k) {
  if (k < 0) {
    if (bt_demo >= 0) battery_read();
    bt_demo = -1;
    return;
  }
  const BattDemo &d = BT_DEMO[k];
  const uint32_t at = time(nullptr) - d.ago;
  bh.unplug = d.b.usb ? 0 : at, bh.unplug_pct = d.from;
  bp.at = d.b.usb ? at : 0, bp.pct = d.from;
  bt_demo = k;
}

static HaloBattery bt_battery() {  // the chip's, or the made-up state's
  return bt_demo >= 0 ? BT_DEMO[bt_demo].b : halo_battery();
}

// From loop(): every 5 s — this slot's value, when USB came or went; a new slot or another power source — into flash
static void battery_poll() {
  if (bt_ask != -2) battery_demo(bt_ask), bt_ask = -2;
  static uint32_t at;
  if (millis() - at < 5000) return;
  at = millis();
  const HaloBattery b = halo_battery();
  if (!b.ok || !b.present || b.percent < 0 || !halo_clock_valid() || bt_demo >= 0) return;
  const uint32_t now = time(nullptr), slot = now / BH_SLOT;
  bool save = false, psave = false;
  if (slot != bh.last) {
    if (!bh.last || slot < bh.last) memset(bh.v, 0xFF, BH_N);  // the first one, or the clock went back
    else
      for (uint32_t s = bh.last + 1; s < slot && s <= bh.last + BH_N; s++) bh.v[s % BH_N] = 0xFF;  // missed (off)
    bh.last = slot, save = true;
  }
  const uint8_t old = bh.v[slot % BH_N];
  const bool usb = b.usb || (old != 0xFF && (old & 0x80));
  bh.v[slot % BH_N] = (uint8_t)b.percent | (usb ? 0x80 : 0);
  if (bh_known && bh_was_usb && !b.usb) bh.unplug = now, bh.unplug_pct = b.percent, save = true;  // unplugged now
  if (bh_known && !bh_was_usb && b.usb) bp.at = now, bp.pct = b.percent, psave = true;            // plugged in now
  if (b.usb && bh.unplug) bh.unplug = 0, save = true;
  if (!b.usb && bp.at) bp.at = 0, psave = true;
  // Started without knowing when it happened: the history's last slot of the other kind
  if (!bh_known && ((!b.usb && !bh.unplug) || (b.usb && !bp.at)))
    for (uint32_t k = 1; k < BH_N && k <= slot; k++) {
      const uint8_t v = bh.v[(slot - k) % BH_N], nx = bh.v[(slot - k + 1) % BH_N];
      if (v == 0xFF || !(v & 0x80) == !b.usb) continue;
      if (b.usb) bp.at = (slot - k + 1) * BH_SLOT, bp.pct = v & 0x7F, psave = true;  // (the percent as USB came)
      else bh.unplug = (slot - k + 1) * BH_SLOT, bh.unplug_pct = nx != 0xFF ? nx & 0x7F : b.percent, save = true;
      break;
    }
  bh_known = true, bh_was_usb = b.usb;
  if (save) bh_prefs.putBytes("hist", &bh, sizeof(bh));
  if (psave) bh_prefs.putBytes("plug", &bp, sizeof(bp));
}

#define BT_GREEN 0x6DD58C    // the level, charging, full
#define BT_RED 0xFF6B6B      // 20 % and lower
#define BT_PRIMARY 0xA8C7FA  // how long it lasts (Wear OS 6 dark scheme)
#define BT_TRACK 0x2A2B2E    // the rest of the line
#define BT_RING_R HALO_SZ(225.0f)     // the line along the bezel: its middle, thickness
#define BT_RING_W HALO_SZ(6.0f)
#define BT_SEGS 8            // the level in 45° pieces: as it grows, only the piece with its end is drawn again
#define BT_WORDS_R HALO_SZ(196.0f)    // the words along the arc: the middle of their letters
#define BT_PCT_Y HALO_SZ(200.0f)      // the middle: the percent, the two lines (one line — all 14 px lower)
#define BT_LINE1_Y HALO_SZ(262.0f)
#define BT_LINE2_Y HALO_SZ(292.0f)
static uint32_t bt_enter_ms;
static HaloEase EASE_EMPH;
static char bt_pct[8], bt_line1[80], bt_line2[80], bt_top[80], bt_bot[80], bt_top_on[80], bt_bot_on[80];  // (UTF-8: Russian is 2 bytes a letter)
static uint32_t bt_c1 = GL_DIM;  // the first line's color
static float bt_mid_caps, bt_mid_t24, bt_mid_t20, bt_mid_pct;
static HaloMask bt_top_m, bt_bot_m;  // the words along the arc, baked when they change
static float bt_top_x, bt_top_y, bt_bot_x, bt_bot_y;
static HaloItem bt_track, bt_fill[BT_SEGS], bt_top_i, bt_bot_i, bt_pct_t, bt_line1_t, bt_line2_t;

static void battery_build() {
  bt_mid_caps = halo_text_mid(gl_t20, "ON BATTERY");
  bt_mid_t24 = halo_text_mid(gl_t24, "About 8 h left");
  bt_mid_t20 = halo_text_mid(gl_t20, "On battery");
  bt_mid_pct = halo_text_mid(gl_n92, "0123456789");
  halo_ease_make(EASE_EMPH, 0.05f, 0.7f, 0.1f, 1);  // emphasized decelerate
}

static void battery_enter() {
  bt_enter_ms = halo_ms();
}

// "3 h 20 min", "40 min", "less than a minute"
static void bt_duration(char *out, int n, uint32_t s) {
  const uint32_t m = s / 60;
  if (m < 1) snprintf(out, n, "%s", TR(FL_BATTERY, "less than a minute", "меньше минуты"));
  else if (m < 60) snprintf(out, n, TR(FL_BATTERY, "%lu min", "%lu мин"), (unsigned long)m);
  else snprintf(out, n, TR(FL_BATTERY, "%lu h %lu min", "%lu ч %lu мин"), (unsigned long)(m / 60), (unsigned long)(m % 60));
}
// A forecast, rounded down (a promise kept): "45 min" (by 5), "1 h 30 min" (by 10), "8 h", "2 days"
static void bt_about(char *out, int n, float s) {
  const int m = (int)(s / 60);
  if (m < 60) snprintf(out, n, TR(FL_BATTERY, "%d min", "%d мин"), max(5, m / 5 * 5));
  else if (m < 120) m % 60 >= 10 ? snprintf(out, n, TR(FL_BATTERY, "1 h %d min", "1 ч %d мин"), m % 60 / 10 * 10) : snprintf(out, n, "%s", TR(FL_BATTERY, "1 h", "1 ч"));
  else if (m < 48 * 60) snprintf(out, n, TR(FL_BATTERY, "%d h", "%d ч"), m / 60);
  else {
    const int d = m / (24 * 60), d10 = d % 10, d100 = d % 100;  // (Russian: 2 дня, 5 дней, 21 день)
    (void)d10, (void)d100;
    snprintf(out, n, "%d %s", d, TR(FL_BATTERY, "days", d10 == 1 && d100 != 11 ? "день" : d10 >= 2 && d10 <= 4 && (d100 < 12 || d100 > 14) ? "дня" : "дней"));
  }
}
static void bt_upper(char *s) {  // (Latin and Cyrillic: lang.h)
  lang_upper(s);
}

// Text by the middle of its letters at y; align 0 — x is the left edge, 1 — the middle
static void bt_text(HaloItem &it, const HaloFont &f, const char *s, float mid, float x, float y, uint32_t color,
                    int align, const HaloView &v, float alpha = 1) {
  it.kind = HI_TEXT, it.font = &f, it.text = s, it.align = align, it.color = color, it.on_black = true;
  it.on = &halo_black, it.x = x, it.y = y + (f.line / 2.0f - mid), it.scale = 1, it.alpha = alpha, it.spacing = 0;
  halo_view_commit(it, v);
}
// The words along the arc, baked again when they change (bt_tick: ~3 ms each — not in the frame the screen opens)
static void bt_bake(HaloMask &m, char *on, const char *s, bool bottom, float &x, float &y) {
  strcpy(on, s);
  if (!*s || !halo_text_arc(m, gl_t20, s, bt_mid_caps, BT_WORDS_R, bottom ? HALO_PI : 0, bottom, 2, &x, &y))
    free((void *)m.bits), free((void *)m.ext), m = {};
}
static void bt_words(HaloItem &it, const HaloMask &m, float x, float y, const HaloView &v) {
  it.kind = HI_MASK, it.mask = &m, it.color = GL_DIM, it.on_black = true, it.on = &halo_black, it.scale = 1;
  it.x = x + m.w / 2.0f, it.y = y + m.h / 2.0f, it.alpha = m.bits ? 1 : 0;
  halo_view_commit(it, v);
}

// What is going on (the top), for how long (the bottom), the forecast and what it cost (the middle)
static void bt_texts() {
  const HaloBattery b = bt_battery();
  const bool has = b.ok && b.present && b.percent >= 0, clock = bt_demo >= 0 || halo_clock_valid();
  const int pct = has ? b.percent : 0;
  const uint32_t now = time(nullptr);
  const bool low = has && !b.usb && pct <= 20;
  char t[48] = "", d[80] = "", a[48];  // (UTF-8: Russian is 2 bytes a letter)
  uint32_t c1 = GL_DIM;
  const char *state = TR(FL_BATTERY, "BATTERY", "БАТАРЕЯ");
  bt_line1[0] = bt_line2[0] = 0;
  if (!b.ok) snprintf(bt_line1, sizeof(bt_line1), "%s", TR(FL_BATTERY, "Reading...", "Чтение..."));
  else if (!b.present) state = TR(FL_BATTERY, "NO BATTERY", "НЕТ БАТАРЕИ"), snprintf(bt_line1, sizeof(bt_line1), "%s", TR(FL_BATTERY, "Powered from USB", "Питание от USB"));
  else if (b.usb) {
    state = b.charging ? TR(FL_BATTERY, "CHARGING", "ЗАРЯДКА") : TR(FL_BATTERY, "ON USB", "ОТ USB");
    const uint32_t s = bp.at && clock && now > bp.at ? now - bp.at : 0;
    const int added = pct - bp.pct;
    if (bp.at && clock) {
      if (s < 60) snprintf(d, sizeof(d), "%s", TR(FL_BATTERY, "just plugged in", "только подключено"));
      else bt_duration(t, sizeof(t), s), snprintf(d, sizeof(d), TR(FL_BATTERY, "plugged in %s", "на USB %s"), t);
    }
    if (!b.charging) {
      c1 = pct >= 99 ? BT_GREEN : GL_DIM;
      snprintf(bt_line1, sizeof(bt_line1), "%s", pct >= 99 ? TR(FL_BATTERY, "Fully charged", "Заряжена") : TR(FL_BATTERY, "Not charging", "Не заряжается"));
    } else if (!bp.at || !clock) {
      c1 = BT_GREEN, snprintf(bt_line1, sizeof(bt_line1), TR(FL_BATTERY, "%.2f V", "%.2f В"), b.mv / 1000.0f);
    } else {
      c1 = BT_GREEN;
      if (added >= 2 && s >= 300) bt_about(a, sizeof(a), (100 - pct) * s / (float)added), snprintf(bt_line1, sizeof(bt_line1), TR(FL_BATTERY, "Full in about %s", "Полная через %s"), a);
      else snprintf(bt_line1, sizeof(bt_line1), "%s", TR(FL_BATTERY, "Estimating...", "Подсчёт..."));
      snprintf(bt_line2, sizeof(bt_line2), TR(FL_BATTERY, "%d%% added since plugged in", "Добавлено %d%% на USB"), max(0, added));
    }
  } else {
    state = low ? TR(FL_BATTERY, "LOW BATTERY", "МАЛО ЗАРЯДА") : TR(FL_BATTERY, "ON BATTERY", "ОТ БАТАРЕИ");
    if (bh.unplug && clock) {
      const uint32_t s = now > bh.unplug ? now - bh.unplug : 0;
      const int used = bh.unplug_pct - pct;
      if (s < 60) snprintf(d, sizeof(d), "%s", TR(FL_BATTERY, "just unplugged", "только отключено"));
      else bt_duration(t, sizeof(t), s), snprintf(d, sizeof(d), TR(FL_BATTERY, "%s unplugged", "без USB %s"), t);
      c1 = low ? BT_RED : BT_PRIMARY;
      if (used >= 2 && s >= 600) bt_about(a, sizeof(a), pct * s / (float)used), snprintf(bt_line1, sizeof(bt_line1), TR(FL_BATTERY, "About %s left", "Хватит на %s"), a);
      else snprintf(bt_line1, sizeof(bt_line1), "%s", TR(FL_BATTERY, "Estimating...", "Подсчёт..."));
      snprintf(bt_line2, sizeof(bt_line2), TR(FL_BATTERY, "%d%% used since unplugged", "Потрачено %d%% без USB"), max(0, used));
    } else {
      snprintf(bt_line1, sizeof(bt_line1), TR(FL_BATTERY, "%.2f V", "%.2f В"), b.mv / 1000.0f);
    }
  }
  if (clock) {
    time_t tn = now;
    struct tm lt;
    localtime_r(&tn, &lt);
    if (fc_h24) snprintf(t, sizeof(t), "%02d:%02d", lt.tm_hour, lt.tm_min);
    else snprintf(t, sizeof(t), "%d:%02d", lt.tm_hour % 12 ? lt.tm_hour % 12 : 12, lt.tm_min);
    snprintf(bt_top, sizeof(bt_top), "%s · %s", state, t);
  } else {
    snprintf(bt_top, sizeof(bt_top), "%s", state);
  }
  if (!*d && has) snprintf(d, sizeof(d), TR(FL_BATTERY, "%.2f V", "%.2f В"), b.mv / 1000.0f);  // (nothing known about the plug: the voltage)
  snprintf(bt_bot, sizeof(bt_bot), "%s", d), bt_upper(bt_bot);
  if (lang_ru(FL_BATTERY)) lang_comma(bt_line1), lang_comma(bt_bot);  // (Russian: «4,08 В»)
  bt_c1 = c1;
}

// Every frame, whatever is on screen (settings_tick): the texts 4 times a second; words that changed — baked, one a
// frame (the minute, the state: the screen opens with them ready)
static void battery_tick() {
  static uint32_t at;
  if (halo_ms() - at >= 250 || !at) at = halo_ms() | 1, bt_texts();
#if !defined(HALO_SQUARE) && !defined(HALO_WATCH) && !defined(HALO_WATCH_WIDE)  // (the square and the watch write their words straight)
  if (strcmp(bt_top_on, bt_top)) bt_bake(bt_top_m, bt_top_on, bt_top, false, bt_top_x, bt_top_y);
  else if (strcmp(bt_bot_on, bt_bot)) bt_bake(bt_bot_m, bt_bot_on, bt_bot, true, bt_bot_x, bt_bot_y);
#endif
}

#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
// A rectangular watch (variant 4C of web/mockups/watch206-screens.html): the title; a battery drawn the screen's width,
// filled as far as the charge (green; 20 % and lower on battery — red), the percent inside it; under it how long it
// lasts and what it cost; for how long at the bottom (spaced capitals). The percent counts up as the screen opens.
// Held wide (4A of web/mockups/watch206-wide2.html): the battery wider and lower, the words under it at the left
#ifdef HALO_WATCH_WIDE
#define BW_X 30.0f
#define BW_TITLE_X 36.0f
#define BW_BODY_W (HALO_W - 2 * BW_X - 22)
#define BW_BODY_Y 84.0f
#define BW_BODY_H 170.0f
#define BW_TX 36.0f        // the words under it: their x and alignment, their lines' y
#define BW_TA 0
#define BW_L1_Y 298.0f
#define BW_L2_Y 328.0f
#define BW_CAPS_Y 364.0f
#else
#define BW_X WATCH_SX(26.0f)
#define BW_TITLE_X BW_X
#define BW_BODY_W (HALO_W - 2 * BW_X - WATCH_SX(18))
#define BW_BODY_Y WATCH_Y(140.0f)  // (the heights: WATCH_Y — the 2.06's, in proportion on a shorter watch)
#define BW_BODY_H WATCH_Y(150.0f)
#define BW_TX CX
#define BW_TA 1
#define BW_L1_Y WATCH_Y(338.0f)
#define BW_L2_Y WATCH_Y(374.0f)
#define BW_CAPS_Y WATCH_Y(452.0f)
#endif
#define BW_LINE WATCH_SX(6.0f)  // the outline's thickness
#define BW_GAP WATCH_SX(8.0f)   // between the outline and the charge
#define BW_OUTLINE 0xC9CACF
static float bw_mid_title;
static HaloItem bw_title, bw_out, bw_in, bw_nub, bw_fill, bw_bot;
#ifdef HAS_APPHEAD
static AppHead bw_head;
#endif

static void battery_layout(const HaloView &v) {
  static bool ready;
  if (!ready) ready = true, bw_mid_title = halo_text_mid(gl_title, "Battery");
  const HaloBattery b = bt_battery();
  const bool has = b.ok && b.present && b.percent >= 0;
  const int pct = has ? b.percent : 0;
  const uint32_t lvl = has && !b.usb && pct <= 20 ? BT_RED : BT_GREEN;
  const float k = halo_ease(EASE_EMPH, (halo_ms() - bt_enter_ms) / 700.0f), shown = pct * k;
  if (has) snprintf(bt_pct, sizeof(bt_pct), "%d%%", (int)lroundf(shown));
  else snprintf(bt_pct, sizeof(bt_pct), "--");
#ifdef HAS_APPHEAD
  ah_layout(bw_head, TR(FL_BATTERY, "Battery", "Батарея"), 0, 1, v);  // (the top line: the gallery's — apphead.h)
#else
  bt_text(bw_title, gl_title, TR(FL_BATTERY, "Battery", "Батарея"), bw_mid_title, BW_TITLE_X, RG_TITLE_Y, GL_TEXT, 0, v);
#endif
  auto box = [&](HaloItem &q, float x, float y, float w, float h, float r, uint32_t c, bool black, float a = 1) {
    q.kind = HI_RRECT, q.x = x + w / 2, q.y = y + h / 2, q.w = w, q.h = h, q.r = r, q.scale = 1, q.color = c, q.alpha = a;
    q.on_black = black, q.on = nullptr;
    halo_view_commit(q, v);
  };
  box(bw_out, BW_X, BW_BODY_Y, BW_BODY_W, BW_BODY_H, WATCH_SY(34), BW_OUTLINE, true);
  // The inside black and the charge — "on black" too: fading (a transition) they are a dimmed color, not blended pixel by
  // pixel (the black one opaque over the outline is what the eye sees anyway). Blended, the watch held wide's back from
  // Battery took 16.5 ms a core a frame (26 Nov 2026)
  box(bw_in, BW_X + BW_LINE, BW_BODY_Y + BW_LINE, BW_BODY_W - 2 * BW_LINE, BW_BODY_H - 2 * BW_LINE, WATCH_SY(28), 0x000000,
      true);
  box(bw_nub, BW_X + BW_BODY_W + WATCH_SX(6), BW_BODY_Y + BW_BODY_H / 2 - WATCH_Y(27), WATCH_SX(12), WATCH_Y(54), WATCH_SX(6),
      BW_OUTLINE, true);
  const float in = BW_LINE + BW_GAP, fw_max = BW_BODY_W - 2 * in, fw = fmaxf(WATCH_SX(44), fw_max * shown / 100);
  box(bw_fill, BW_X + in, BW_BODY_Y + in, fw, BW_BODY_H - 2 * in, WATCH_SY(22), lvl, true, has && shown > 0.5f ? 1 : 0);
  // The percent inside: dark on the charge when it is wide enough, else light on the black
  const float tw = halo_text_width(gl_n92, bt_pct), tx = BW_X + in + WATCH_SX(22);
  const bool on_fill = has && fw >= tw + WATCH_SX(44);
  HaloItem &pt = bt_pct_t;
  pt.kind = HI_TEXT, pt.font = &gl_n92, pt.text = bt_pct, pt.align = 0, pt.color = on_fill ? 0x10241A : has ? GL_TEXT : GL_DIM;
  pt.on_black = !on_fill, pt.on = on_fill ? &bw_fill : &halo_black, pt.x = tx;
  pt.y = BW_BODY_Y + BW_BODY_H / 2 + (gl_n92.line / 2.0f - bt_mid_pct), pt.scale = 1, pt.alpha = 1, pt.spacing = 0;
  halo_view_commit(pt, v);
  const float dy = bt_line2[0] ? 0 : HALO_SZ(16.0f);
  bt_text(bt_line1_t, gl_t24, bt_line1, bt_mid_t24, BW_TX, BW_L1_Y + dy, bt_c1, BW_TA, v);
  bt_text(bt_line2_t, gl_t20, bt_line2, bt_mid_t20, BW_TX, BW_L2_Y, GL_DIM, BW_TA, v, bt_line2[0] ? 1 : 0);
  HaloItem &bb = bw_bot;  // (spaced capitals: as bt_text, with letter spacing)
  bb.kind = HI_TEXT, bb.font = &gl_t20, bb.text = bt_bot, bb.align = BW_TA, bb.color = GL_DIM, bb.on_black = true, bb.on = &halo_black;
  bb.x = BW_TX, bb.y = BW_CAPS_Y + (gl_t20.line / 2.0f - bt_mid_caps), bb.scale = 1, bb.alpha = 1, bb.spacing = 2;
  halo_view_commit(bb, v);
}

static void battery_draw() {
#ifdef HAS_APPHEAD
  ah_draw(bw_head);
#else
  halo_item_draw(bw_title);
#endif
  halo_item_draw(bw_out), halo_item_draw(bw_in), halo_item_draw(bw_nub), halo_item_draw(bw_fill);
  halo_item_draw(bt_pct_t), halo_item_draw(bt_line1_t), halo_item_draw(bt_line2_t), halo_item_draw(bw_bot);
}
#elif defined(HALO_SQUARE)
// The square (variant 1B of web/mockups/square-battery.html): the title and the state; the percent with how long it
// lasts and what it cost beside it; under them the last 24 hours — a bar every 30 min from the history the board keeps
// (bh: the round watch kept it for its forecast only), dark green where it was on USB, bright since it was unplugged;
// for how long at the bottom. The bars are three masks (a color each: on USB, on battery before, since the unplug)
// baked when a slot changes: as 48 items they cost 8.5 ms a frame on each core while the screen moved in.
#define BQ_X0 16.0f      // the chart: the bars' box
#define BQ_X1 434.0f
#define BQ_Y0 196.0f
#define BQ_Y1 384.0f
#define BQ_GRID 0x26282C
#define BQ_USB 0x3E7D52  // a slot on USB
#define BQ_OLD 0x5FAE79  // on battery before the last unplug
extern const HaloFont gl_r_title, gl_c_t14;
static char bq_state[48];
static float bq_mid_title, bq_mid_14;
static HaloItem bq_title, bq_state_t, bq_bars[3], bq_grid[3], bq_glab[3], bq_xlab[3], bq_bot;
static HaloMask bq_m[3];  // the bars: on USB, on battery before the last unplug, since it
static uint32_t bq_sig;
static const char *const BQ_GLAB[3] = {"0%", "50%", "100%"};
static const char *const BQ_XLAB[3] = {"24 h ago", "12 h", "Now"};
#if HAS_LANG
static const char *const BQ_XLAB_RU[3] = {"24 ч назад", "12 ч", "Сейчас"};
#endif

// Spaced capitals by the middle of their letters (bt_text with letter spacing)
static void bq_caps(HaloItem &it, const char *s, float x, float y, int align, const HaloView &v) {
  it.kind = HI_TEXT, it.font = &gl_c_t14, it.text = s, it.align = align, it.color = GL_DIM, it.on_black = true;
  it.on = &halo_black, it.x = x, it.y = y + (gl_c_t14.line / 2.0f - bq_mid_14), it.scale = 1, it.alpha = 1, it.spacing = 2;
  halo_view_commit(it, v);
}

// Slot k of the chart (0 — 24 h ago, BH_N − 1 — now): the percent (−1 — nothing kept then), on USB
static int bq_slot(int k, bool &usb) {
  usb = false;
  if (bt_demo >= 0) {  // (the made-up states: a made-up day — on battery overnight, charged, on USB, unplugged 3 h 20 min ago)
    const float h = 24 - k / 2.0f;
    float p;
    if (h > 14) p = 60 - (24 - h) * 3.5f;
    else if (h > 11) p = 25 + (14 - h) * 22, usb = true;
    else if (h > 3.4f) p = fminf(100, 91 + (11 - h) * 1.3f), usb = true;
    else p = 100 - (3.4f - h) * 8.4f;
    return (int)constrain(p, 4.0f, 100.0f);
  }
  if (!bh.last) return -1;
  const uint32_t now = halo_clock_valid() ? (uint32_t)time(nullptr) / BH_SLOT : bh.last, slot = now - (BH_N - 1 - k);
  if (slot > bh.last || slot + BH_N <= bh.last) return -1;
  const uint8_t v = bh.v[slot % BH_N];
  if (v == 0xFF) return -1;
  usb = v & 0x80;
  return v & 0x7F;
}

// The bars into the masks, when a slot, the unplug or the made-up state changed
static void bq_bake() {
  const int w = (int)(BQ_X1 - BQ_X0), h = (int)(BQ_Y1 - BQ_Y0), stride = (w + 1) / 2;
  const uint32_t unplug_slot = bh.unplug ? bh.unplug / BH_SLOT : 0, now_slot = halo_clock_valid() ? (uint32_t)time(nullptr) / BH_SLOT : bh.last;
  int8_t pct[BH_N];
  uint8_t cat[BH_N];
  uint32_t sig = 2166136261u ^ (uint32_t)(bt_demo + 2);
  for (int i = 0; i < BH_N; i++) {
    bool usb;
    pct[i] = (int8_t)bq_slot(i, usb);
    const bool since = bt_demo >= 0 ? i > 40 : unplug_slot && now_slot - (BH_N - 1 - i) >= unplug_slot;
    cat[i] = usb ? 0 : since ? 2 : 1;
    sig = (sig ^ ((uint8_t)pct[i] | cat[i] << 8)) * 16777619u;
  }
  if ((sig | 1) == bq_sig) return;
  for (int c = 0; c < 3; c++) {
    HaloMask &m = bq_m[c];
    if (!m.bits) {
#ifdef __EMSCRIPTEN__
      m.bits = (const uint8_t *)malloc(stride * h), m.ext = (const uint8_t *)malloc(2 * h);
#else
      m.bits = (const uint8_t *)heap_caps_malloc(stride * h, MALLOC_CAP_SPIRAM);
      m.ext = (const uint8_t *)heap_caps_malloc(2 * h, MALLOC_CAP_SPIRAM);
#endif
      if (!m.bits || !m.ext) {
        free((void *)m.bits), free((void *)m.ext), m = {};
        return;
      }
      m.w = w, m.h = h, m.ox = m.oy = 0, m.adv = w;
    }
    uint8_t *bits = (uint8_t *)m.bits, *ext = (uint8_t *)m.ext;
    memset(bits, 0, stride * h);
    for (int y = 0; y < h; y++) ext[2 * y] = 1, ext[2 * y + 1] = 0;
    const float bw = (float)w / BH_N;
    for (int i = 0; i < BH_N; i++) {
      if (cat[i] != c || pct[i] < 0) continue;
      const float top = h - fmaxf(3, h * pct[i] / 100.0f), xa = i * bw + 1, xb = xa + bw - 2.5f;
      for (int x = (int)xa; x <= (int)xb && x < w; x++) {
        const float cx = halo_clamp01(fminf(xb, x + 1.0f) - fmaxf(xa, (float)x));  // (the bar's edges: a part of a column)
        for (int y = max(0, (int)top); y < h; y++) {
          const float cov = cx * halo_clamp01(y + 1.0f - top);
          const int a = (int)(cov * 15 + 0.5f);
          if (a <= 0) continue;
          bits[y * stride + x / 2] |= (x & 1) ? a : a << 4;
          if (ext[2 * y] > ext[2 * y + 1]) ext[2 * y] = min(x, 255);
          ext[2 * y + 1] = min(x, 255);  // (255 — to the end of the row: the mask is wider than a byte)
        }
      }
    }
  }
  bq_sig = sig | 1;
}

static void battery_layout(const HaloView &v) {
  static bool ready;
  if (!ready) ready = true, bq_mid_title = halo_text_mid(gl_r_title, "Battery"), bq_mid_14 = halo_text_mid(gl_c_t14, "ON BATTERY 0123456789%");
  const HaloBattery b = bt_battery();
  const bool has = b.ok && b.present && b.percent >= 0;
  const float k = halo_ease(EASE_EMPH, (halo_ms() - bt_enter_ms) / 700.0f);
  if (has) snprintf(bt_pct, sizeof(bt_pct), "%d%%", (int)lroundf(b.percent * k));
  else snprintf(bt_pct, sizeof(bt_pct), "--");
  const char *dot = strstr(bt_top, " \xC2\xB7 ");  // (the state, without the time: the time is at the top right)
  snprintf(bq_state, sizeof(bq_state), "%.*s", dot ? (int)(dot - bt_top) : (int)strlen(bt_top), bt_top);
  bt_text(bq_title, gl_r_title, TR(FL_BATTERY, "Battery", "Батарея"), bq_mid_title, RG_PAD, RG_TITLE_Y, GL_TEXT, 0, v);
  bq_caps(bq_state_t, bq_state, 16, 66, 0, v);
  const float dy = bt_line2[0] ? 0 : HALO_SZ(16.0f);  // (one line: by the percent's middle)
  bt_text(bt_pct_t, gl_n92, bt_pct, bt_mid_pct, 16, 124, has ? GL_TEXT : GL_DIM, 0, v);
  bt_text(bt_line1_t, gl_t24, bt_line1, bt_mid_t24, 202, 108 + dy, bt_c1, 0, v);
  bt_text(bt_line2_t, gl_t20, bt_line2, bt_mid_t20, 202, 138, GL_DIM, 0, v, bt_line2[0] ? 1 : 0);
  for (int j = 0; j < 3; j++) {  // the 0, 50 and 100 % lines, their words at the right
    const float y = BQ_Y1 - (BQ_Y1 - BQ_Y0) * j / 2;
    HaloItem &g = bq_grid[j];
    g.kind = HI_RRECT, g.x = (BQ_X0 + BQ_X1) / 2, g.y = y, g.w = BQ_X1 - BQ_X0, g.h = 1.5f, g.r = 0.75f, g.scale = 1;
    g.color = BQ_GRID, g.alpha = 1, g.on_black = true, g.on = nullptr;
    halo_view_commit(g, v);
    bt_text(bq_glab[j], gl_c_t14, BQ_GLAB[j], bq_mid_14, W - 16, y, GL_DIM, 2, v);
    bt_text(bq_xlab[j], gl_c_t14, TR(FL_BATTERY, BQ_XLAB[j], BQ_XLAB_RU[j]), bq_mid_14, j == 0 ? BQ_X0 : j == 1 ? (BQ_X0 + BQ_X1) / 2 : BQ_X1, 410, GL_DIM, j, v);
  }
  // the bars: on USB dark, on battery before the unplug middle, since it bright (low — red)
  bq_bake();
  const uint32_t col[3] = {BQ_USB, BQ_OLD, (uint32_t)(has && !b.usb && b.percent <= 20 ? BT_RED : BT_GREEN)};
  for (int c = 0; c < 3; c++) {
    HaloItem &q = bq_bars[c];
    q.kind = HI_MASK, q.mask = &bq_m[c], q.color = col[c], q.on_black = true, q.on = &halo_black, q.scale = 1;
    q.x = (BQ_X0 + BQ_X1) / 2, q.y = (BQ_Y0 + BQ_Y1) / 2, q.alpha = bq_m[c].bits ? 1 : 0;
    q.v = (bq_sig >> (8 * c) & 255) / 256.0f;  // (not used by a mask: new bars in the same memory must redraw it)
    halo_view_commit(q, v);
  }
  bq_caps(bq_bot, bt_bot, CX, 454, 1, v);
}

static void battery_draw() {
  halo_item_draw(bq_title), halo_item_draw(bq_state_t);
  halo_item_draw(bt_pct_t), halo_item_draw(bt_line1_t), halo_item_draw(bt_line2_t);
  for (auto &g : bq_grid) halo_item_draw(g);
  for (auto &q : bq_bars) halo_item_draw(q);
  for (auto &t : bq_glab) halo_item_draw(t);
  for (auto &t : bq_xlab) halo_item_draw(t);
  halo_item_draw(bq_bot);
}
#else

static void battery_layout(const HaloView &v) {
  const HaloBattery b = bt_battery();
  const bool has = b.ok && b.present && b.percent >= 0;
  const int pct = has ? b.percent : 0;
  const uint32_t lvl = has && !b.usb && pct <= 20 ? BT_RED : BT_GREEN;
  // The percent counts up as the screen opens, the line along the bezel grows along (in pieces: one ring would be the
  // whole screen drawn again every frame — its box is the screen)
  const float k = halo_ease(EASE_EMPH, (halo_ms() - bt_enter_ms) / 700.0f), shown = pct * k;
  bt_track.kind = HI_RING, bt_track.x = bt_track.y = CX, bt_track.r = BT_RING_R, bt_track.w = BT_RING_W;
  bt_track.scale = 1, bt_track.v = 1, bt_track.color = BT_TRACK, bt_track.color2 = 0, bt_track.alpha = 1;
  bt_track.on_black = true;
  halo_view_commit(bt_track, v);
  const float end = 2 * HALO_PI * shown / 100, seg = 2 * HALO_PI / BT_SEGS;
  for (int i = 0; i < BT_SEGS; i++) {
    HaloItem &f = bt_fill[i];
    f.kind = HI_ARC, f.x = f.y = CX, f.r = BT_RING_R, f.w = BT_RING_W, f.scale = 1, f.color = lvl, f.on_black = true;
    f.a0 = i * seg, f.a1 = fminf(end, (i + 1) * seg), f.alpha = end > i * seg + 0.001f ? 1 : 0;
    if (f.a1 < f.a0) f.a1 = f.a0;
    halo_view_commit(f, v);
  }
  if (has) snprintf(bt_pct, sizeof(bt_pct), "%d%%", (int)lroundf(shown));
  else snprintf(bt_pct, sizeof(bt_pct), "--");
  bt_words(bt_top_i, bt_top_m, bt_top_x, bt_top_y, v);
  bt_words(bt_bot_i, bt_bot_m, bt_bot_x, bt_bot_y, v);
  const float dy = bt_line2[0] ? 0 : HALO_SZ(14.0f);  // one line: the middle a bit lower
  bt_text(bt_pct_t, gl_n92, bt_pct, bt_mid_pct, CX, BT_PCT_Y + dy, has ? GL_TEXT : GL_DIM, 1, v);
  bt_text(bt_line1_t, gl_t24, bt_line1, bt_mid_t24, CX, BT_LINE1_Y + dy, bt_c1, 1, v);
  bt_text(bt_line2_t, gl_t20, bt_line2, bt_mid_t20, CX, BT_LINE2_Y, GL_DIM, 1, v, bt_line2[0] ? 1 : 0);
}

static void battery_draw() {
  halo_item_draw(bt_track);
  for (auto &it : bt_fill) halo_item_draw(it);
  halo_item_draw(bt_top_i), halo_item_draw(bt_bot_i);
  halo_item_draw(bt_pct_t), halo_item_draw(bt_line1_t), halo_item_draw(bt_line2_t);
}
#endif  // HALO_SQUARE
#endif

// ---------- Music: HaloWatch's player and its music, one to one; the Recorder ----------
#if HAS_MUSIC || HAS_RECORDER || HAS_VIDEO || HAS_RADIO || (HAS_POMODORO && !defined(HALO_NO_SPEAKER)) || HAS_AGENT_NET
#include "sound.h"   // one speaker for both: the recorder's playback first, else the music
#endif
#if HAS_MUSIC || HAS_RECORDER || HAS_SHADE || HAS_RADIO
#include "volume.h"  // … and one volume: the player's volume screen, for both (and the quick settings panel's slider)
#endif
#if HAS_RADIO
static void rd_other_sound();  // (radio.h: the Music or the Recorder starts — the radio stops)
#endif
#if HAS_MUSIC
#include "music.h"   // the tracks in the flash's "ffat" partition, the IMA ADPCM decoder, the sound through Halo
#include "player.h"  // the Music screen: WearKit's player on Halo
#endif
#if HAS_RECORDER
#include "recorder.h"  // the Recorder: the microphones, a dotted wave, play it back, forget it
#endif
#if HAS_POMODORO
#include "pomodoro.h"  // Pomodoro: focus intervals and breaks, the alert, its settings
#endif
#if HAS_TIMER
#include "timer.h"  // Timer: saved timers as tiles, drums for a new one, the motor at the end, Always On's line
#endif
#if HAS_PHONE
#include "phone.h"  // Phone: Pair and Unpair, whether the phone is linked
#endif
#if HAS_WLINK
#include "wlink.h"  // Watch: the room receiver finds the watch and keeps it
#endif
#if HAS_AODSET
#include "aodset.h"  // Always On's settings: the chips and switches of the editor's Always On, on the watch
#endif
#if HAS_THEMESET
#include "themeset.h"  // Theme: its switch and schedule
#endif
#if HAS_UPDSET
#include "updset.h"  // Update: the slider into Update mode
#endif
#if HAS_VACUUM
#include "vacuum.h"  // Vacuum: the status, the slider Mop · Dock · Vacuum, Popka on the vacuum or three pages
#endif
#if HAS_RADIO
#include "radio.h"  // the Radio: the tuner, Browse (the catalog's folders), the stream (radio_net.h)
#endif
#include "games.h"  // the Games: self-playing snakes (only the ones added)
#include "race3d.h"  // 3D Race: a game to play, the hand is the wheel (the 2.06 held wide)
#if HAS_VIDEO
#include "video.h"  // the Video app: tiles of the card's clips and a player
#endif

// ---------- Both: the layers in face.h's screens, flash, the frame ----------
static bool st_has(const FaceScreen &S, uint8_t kind) {
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == kind && !S.layers[i].hidden) return true;
  return false;
}

// Before halo_begin: the saved brightness (the panel starts at it), the battery's history
static void settings_load() {
#if (HAS_VIDEO || HAS_RADIO) && CONFIG_IDF_TARGET_ESP32P4 && !defined(__EMSCRIPTEN__) && FN_WIFI
  void hf_tiles(int n);  // (the P4 port's, ports/p4_lcd7/halo_p4.h: only video_hw.h includes that, and a Radio without Video
                         // did not build — 17 Nov 2026)
  hf_tiles(2);  // (Wi-Fi, the card and the JPEG decoder leave the speaker's DMA buffers no room otherwise: measured, boards/p4lcd7/p4-video.md;
                // the Radio's stream too: "i2s channel not enabled", 6 KB of internal memory left — 15 Nov 2026)
#endif
#if HAS_DISPLAY
  dp_prefs.begin("popkawatch", false);
  dp_value = dp_saved = dp_seen = constrain((int)dp_prefs.getUChar("bright", DP_DEFAULT), 0, DP_STEPS);
  dp_shown = dp_from = dp_value, pw_awake_level = DP_LEVEL[dp_value];
#ifdef DP_FINE
  {  // (between the steps — when it is the saved step's own: a step saved later by Settings drops it)
    const float f = dp_prefs.getFloat("brightf", -1);
    dp_fine_saved = dp_fine_seen = f;
    if (f >= 0 && f <= DP_STEPS && (int)(f + 0.5f) == dp_value) dp_fine = f, dp_shown = dp_from = f, pw_awake_level = dp_level(f);
  }
#endif
#endif
#if HAS_AODSET
  ao_load();  // (Always On's changed on the watch: over the editor's values, unless a Load brought other ones)
#endif
#if HAS_BATTERY
  bh_prefs.begin("battery", false);
  battery_read();
#ifdef __EMSCRIPTEN__
  battery_demo(0);  // (the editor's page: on battery for a while — not the desk's "on USB, full")
#endif
  halo_command("batdemo", [](const char *a) {  // batdemo [battery|charging|low|full|off]; alone — on and off
    while (*a == ' ') a++;
    int k = !*a ? (bt_demo >= 0 ? -1 : 0) : -1;
    for (int i = 0; i < BT_DEMO_N; i++)
      if (!strncmp(a, BT_DEMO[i].name, strlen(BT_DEMO[i].name))) k = i;
    bt_ask = k;
  });
#endif
}

static void settings_build() {  // the fonts' middles (face_build)
  dev_build();
#if HAS_DISPLAY
  display_build();
#endif
#if HAS_MUSIC
  music_begin();  // the tracks — from the flash's partition (tools/halo_music.py): before the player measures them
  player_build();
#endif
#if HAS_RECORDER
  recorder_build();
#endif
#if HAS_POMODORO
  pomodoro_build();
#endif
#if HAS_TIMER
  timer_build();
#endif
#if HAS_VACUUM
  vacuum_build();
#endif
#if HAS_PHONE
  phone_build();
#endif
#if HAS_WLINK
  wlink_build();
#endif
#if HAS_AODSET
  aodset_build();
#endif
#if HAS_THEMESET
  themeset_build();
#endif
#if HAS_UPDSET
  updset_build();
#endif
#if HAS_RADIO
  radio_build();
#endif
#if HAS_GAMES
  games_build();
#endif
#if HAS_RACE
  race_build();
#endif
#if HAS_VIDEO
  video_build();
#endif
#if HAS_BATTERY
  battery_build();
#endif
}

// From loop() (a flash write stalls the other core for a moment — not in the middle of a frame): the brightness 0.8 s
// after the last change (not on every step of a drag); the battery's slot
static void settings_poll() {
  dev_poll();
#if HAS_DISPLAY
  const int v = dp_value;
  if (v != dp_seen) dp_seen = v, dp_changed_at = millis();
  if (v != dp_saved && millis() - dp_changed_at > 800) {
    dp_prefs.putUChar("bright", v), dp_saved = v;
    LOG("brightness %d/%d (%d) saved\n", v, DP_STEPS, DP_LEVEL[v]);
  }
#ifdef DP_FINE
  const float fv = dp_fine;
  if (fv != dp_fine_seen) dp_fine_seen = fv, dp_fine_at = millis();
  if (fv != dp_fine_saved && millis() - dp_fine_at > 800) {
    dp_prefs.putFloat("brightf", fv), dp_fine_saved = fv;
    if (fv >= 0) LOG("brightness %.2f/%d (%d) saved\n", fv, DP_STEPS, dp_level(fv));
  }
#endif
#endif
#if HAS_BATTERY
  battery_poll();
#endif
#if HAS_RADIO
  radio_poll();  // the favourites (hearts) into flash
#endif
#if HAS_POMODORO
  pm_save_poll();  // its settings into flash
#endif
#if HAS_AODSET
  ao_save_poll();  // Always On's, changed on the watch
#endif
}

static void settings_tick(float dt) {  // every frame, whatever is on screen
  dev_tick(dt);
#if HAS_DISPLAY
  display_tick(dt);
#endif
#if HAS_BATTERY
  battery_tick();
#endif
#if HAS_MUSIC || HAS_RECORDER || HAS_SHADE || HAS_RADIO
  vol_tick(dt);  // the volume screen and the level at the edge (volume.h)
#endif
#if HAS_MUSIC
  player_tick(dt);  // the music and the player's animations — it plays with the screen closed too
#endif
#if HAS_RECORDER
  recorder_tick(dt);  // the microphones, the wave, the timer; the screen gone — the recording stops
#endif
#if HAS_POMODORO
  pomodoro_tick(dt);  // the interval runs out with the screen closed too
#endif
#if HAS_TIMER
  timer_tick(dt);  // the timer ends with the screen closed too; the ringing
#endif
#if HAS_VACUUM
  vacuum_tick(dt);  // the vacuum works with the screen closed too
#endif
#if HAS_RADIO
  radio_tick(dt);  // the scale settling, the song's line — it plays with the screen closed too
#endif
#if HAS_GAMES
  games_tick(dt);  // the game on screen plays
#endif
#if HAS_RACE
  race_tick(dt);
#endif
#if HAS_VIDEO
  video_tick(dt);  // the player's clock and animations
#endif
}
// Recording or playing back, a game on screen: not idle (power.h keeps Always On away)
static bool settings_busy() {
  bool busy = false;
#if HAS_RECORDER
  busy |= rc_busy();
#endif
#if HAS_POMODORO
  busy |= pm_busy();  // (the alert ringing)
#endif
#if HAS_TIMER
  busy |= tm_busy();  // (Time's up ringing)
#endif
#if HAS_PHONE
  busy |= ph_busy();  // (looking for a phone)
#endif
#if HAS_GAMES
  busy |= games_busy();
#endif
#if HAS_RACE
  busy |= race_busy();
#endif
#if HAS_VIDEO
  busy |= video_busy();
#endif
  return busy;
}
// Asleep: when something wants the board up again — ms from now (0 — nothing does): power.h sets its timer so
static uint32_t settings_wake_ms() {
  uint32_t ms = 0;
#if HAS_POMODORO
  ms = pm_wake_ms();  // the interval's end
#endif
#if HAS_TIMER
  const uint32_t t = tm_wake_ms();  // the timer's end
  if (t && (!ms || t < ms)) ms = t;
#endif
  return ms;
}
// … and it is time now: power.h brings the screen back (before the frame's tick, which would let it sleep again)
static bool settings_due() {
  bool due = false;
#if HAS_POMODORO
  due |= pm_due();
#endif
#if HAS_TIMER
  due |= tm_due();
#endif
  return due;
}

// A screen with a section: opened, on top and still, laid out, drawn (face.h)
static void settings_enter(const FaceScreen &S) {
#if HAS_DISPLAY
  if (st_has(S, FL_DISPLAY)) display_enter();
#endif
#if HAS_BATTERY
  if (st_has(S, FL_BATTERY)) battery_enter();
#endif
#if HAS_MUSIC
  if (st_has(S, FL_MUSIC)) player_enter();
#endif
#if HAS_RECORDER
  if (st_has(S, FL_RECORDER)) recorder_enter();
#endif
#if HAS_POMODORO
  if (st_has(S, FL_POMODORO)) pomodoro_enter();
#endif
#if HAS_TIMER
  if (st_has(S, FL_TIMER)) timer_enter();
#endif
#if HAS_PHONE
  if (st_has(S, FL_PHONE)) phone_enter();
#endif
#if HAS_WLINK
  if (st_has(S, FL_WLINK)) wlink_enter();
#endif
#if HAS_AODSET
  if (st_has(S, FL_AODSET)) aodset_enter();
#endif
#if HAS_THEMESET
  if (st_has(S, FL_THEMESET)) themeset_enter();
#endif
#if HAS_UPDSET
  if (st_has(S, FL_UPDSET)) updset_enter();
#endif
#if HAS_VACUUM
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_VACUUM && !S.layers[i].hidden) vc_layer = &S.layers[i], vacuum_enter(vc_look_of(&S.layers[i]));
#endif
#if HAS_RADIO
  if (st_has(S, FL_RADIO)) radio_enter();
#ifdef HALO_ROUND  // (the round board's other Radio screens)
  if (st_has(S, FL_RBROWSE)) rb_enter();
  if (st_has(S, FL_RFOLDER)) rs_enter();
  if (st_has(S, FL_RVOLUME)) rv_enter();
#endif
#endif
#if HAS_VIDEO
  if (st_has(S, FL_VIDEO)) video_enter();
#endif
}
static void settings_update(const FaceScreen &S, float dt) {
#if HAS_DISPLAY
  if (st_has(S, FL_DISPLAY)) display_update(dt);
#endif
#if HAS_MUSIC
  if (st_has(S, FL_MUSIC)) player_update(dt);
#endif
#if HAS_RECORDER
  if (st_has(S, FL_RECORDER)) recorder_update(dt);
#endif
#if HAS_POMODORO
  if (st_has(S, FL_POMODORO)) pomodoro_update(dt);
#endif
#if HAS_TIMER
  if (st_has(S, FL_TIMER)) timer_update(dt);
#endif
#if HAS_PHONE
  if (st_has(S, FL_PHONE)) phone_update(dt);
#endif
#if HAS_WLINK
  if (st_has(S, FL_WLINK)) wlink_update(dt);
#endif
#if HAS_AODSET
  if (st_has(S, FL_AODSET)) aodset_update(dt);
#endif
#if HAS_THEMESET
  if (st_has(S, FL_THEMESET)) themeset_update(dt);
#endif
#if HAS_UPDSET
  if (st_has(S, FL_UPDSET)) updset_update(dt);
#endif
#if HAS_VACUUM
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_VACUUM && !S.layers[i].hidden) vc_layer = &S.layers[i], vacuum_update(dt, vc_look_of(&S.layers[i]));
#endif
#if HAS_RADIO
  if (st_has(S, FL_RADIO)) radio_update(S, dt);
#ifdef HALO_ROUND
  if (st_has(S, FL_RBROWSE)) rb_update_on(S, dt);
  if (st_has(S, FL_RFOLDER)) rs_update(dt);
  if (st_has(S, FL_RVOLUME)) rv_update(dt);
#endif
#endif
#if HAS_VIDEO
  if (st_has(S, FL_VIDEO)) video_update(dt);
#endif
}
static void settings_layout(FaceRun &R, uint8_t kind, const HaloView &v) {
#if HAS_DISPLAY
  if (kind == FL_DISPLAY) display_layout(v);
#endif
#if HAS_BATTERY
  if (kind == FL_BATTERY) battery_layout(v);
#endif
#if HAS_MUSIC
  if (kind == FL_MUSIC) player_layout(v);
#endif
#if HAS_RECORDER
  if (kind == FL_RECORDER) recorder_layout(v);
#endif
#if HAS_POMODORO
  if (kind == FL_POMODORO) pomodoro_layout(v);
#endif
#if HAS_TIMER
  if (kind == FL_TIMER) timer_layout(v);
#endif
#if HAS_PHONE
  if (kind == FL_PHONE) phone_layout(v);
#endif
#if HAS_WLINK
  if (kind == FL_WLINK) wlink_layout(v);
#endif
#if HAS_AODSET
  if (kind == FL_AODSET) aodset_layout(v);
#endif
#if HAS_THEMESET
  if (kind == FL_THEMESET) themeset_layout(v);
#endif
#if HAS_UPDSET
  if (kind == FL_UPDSET) updset_layout(v);
#endif
#if HAS_VACUUM
  if (kind == FL_VACUUM) vacuum_layout(v);
#endif
#if HAS_RADIO
  if (kind == FL_RADIO) radio_layout(v);
#ifdef HALO_ROUND
  if (kind == FL_RBROWSE) rb_layout_on(v);
  if (kind == FL_RFOLDER) rs_layout_on(v);
  if (kind == FL_RVOLUME) rv_layout(v);
#endif
#endif
#if HAS_VIDEO
  if (kind == FL_VIDEO) video_layout(v);
#endif
#if HAS_GAMES
  if (fl_game(kind)) games_layout(kind, v);
#endif
#if HAS_RACE
  if (kind == FL_RACE) race_layout(v);
#endif
#ifdef HALO_ROUND
  R.box[0] = R.box[1] = 7, R.box[2] = R.box[3] = W - 7;  // (the editor: the whole screen)
  R.ax = R.ay = CX;
#else
  R.box[0] = R.box[1] = 7, R.box[2] = W - 7, R.box[3] = HALO_H - 7, R.ax = CX, R.ay = CY;
#endif
}
static void settings_draw(uint8_t kind) {
#if HAS_DISPLAY
  if (kind == FL_DISPLAY) display_draw();
#endif
#if HAS_BATTERY
  if (kind == FL_BATTERY) battery_draw();
#endif
#if HAS_MUSIC
  if (kind == FL_MUSIC) player_draw();
#endif
#if HAS_RECORDER
  if (kind == FL_RECORDER) recorder_draw();
#endif
#if HAS_POMODORO
  if (kind == FL_POMODORO) pomodoro_draw();
#endif
#if HAS_TIMER
  if (kind == FL_TIMER) timer_draw();
#endif
#if HAS_PHONE
  if (kind == FL_PHONE) phone_draw();
#endif
#if HAS_WLINK
  if (kind == FL_WLINK) wlink_draw();
#endif
#if HAS_AODSET
  if (kind == FL_AODSET) aodset_draw();
#endif
#if HAS_THEMESET
  if (kind == FL_THEMESET) themeset_draw();
#endif
#if HAS_UPDSET
  if (kind == FL_UPDSET) updset_draw();
#endif
#if HAS_VACUUM
  if (kind == FL_VACUUM) vacuum_draw();
#endif
#if HAS_RADIO
  if (kind == FL_RADIO) radio_draw();  // (round: its parts draw themselves, the volume screen goes over them: face.h)
#ifdef HALO_ROUND
  if (kind == FL_RBROWSE) rb_draw();
  if (kind == FL_RFOLDER) rs_draw();
  if (kind == FL_RVOLUME) vol_draw();
#endif
#endif
#if HAS_VIDEO
  if (kind == FL_VIDEO) video_draw();
#endif
#if HAS_GAMES
  if (fl_game(kind)) games_draw(kind);
#endif
#if HAS_RACE
  if (kind == FL_RACE) race_draw();
#endif
}
