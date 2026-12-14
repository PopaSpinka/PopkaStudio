// updset.h — Settings › Update on the watch (12 Dec 2026, web/mockups/watch206-update.html variant 4 "Slider", the
// user's pick): the way into Update mode (updmode.h: um_go — the updater in the other slot, docs/updater.md) as "slide
// to power off". At the top what is on the watch — the firmware and its revision, when it was loaded — and where the
// studio is (its Wi-Fi); at the bottom a track the width of the screen with a round knob: the knob carried to the end —
// "Restarting" — the watch goes into Update mode. Let go before the end — it slides back.
// Not now (the knob grey, the reason in the track): the battery below 15 % and not on USB (the updater would refuse the
// Load anyway), no updater on the watch (a Load by USB puts it there).
// A layer of a screen of its own (FL_UPDSET): the editor puts its card into Gallery › Settings (PopkaWatch, a board whose
// passport says "updater"). It costs nothing until shown: no timers, no radio (docs/popkawatch-core.md). Included from
// settings.h.
#pragma once

#if !defined(__EMSCRIPTEN__)
static void um_go(const char *why);  // (updmode.h)
static uint32_t um_version();
#endif
#ifndef POPKA_VERSION
#define POPKA_VERSION "dev"
#endif
#ifndef POPKA_REV
#define POPKA_REV 0
#endif
#ifndef POPKA_LOADED
#define POPKA_LOADED "-"
#endif

// Its own fonts (studio.py UPDSET_FONTS): Font Awesome's microchip, wifi, download — the rows' dots; the knob's arrow
extern const HaloFont gl_up_ic26, gl_up_ic34;
#define UP_IC_CHIP "\xEF\x8B\x9B"  // 0xF2DB
#define UP_IC_WIFI "\xEF\x87\xAB"  // 0xF1EB
#define UP_IC_DOWN "\xEF\x80\x99"  // 0xF019

#define UP_ACC 0x8FD8D2    // Update's colour (Display #A4A7F9, Phone #7FD49B)
#define UP_TRACK 0x1F2F2E  // the track: the colour at 22 % on black
#define UP_INK 0x1B1B1F
#define UP_PILL 0x26292D
#define UP_OFF 0x5E5F64
#define UP_WARN 0xF2B8B5
#define UP_MIN_PCT 15      // (firmware/Updater: no Load on battery below this)

// ---------- Places (the mockup's numbers; a text's y — its letters' middle) ----------
#if defined(HALO_WATCH_WIDE)  // 502 x 410
#define UP_TOP 0.0f
#define UP_TRACK_Y 280.0f
#else                         // 410 x 502: the title lower, the rows and the track with it
#define UP_TOP 52.0f
#define UP_TRACK_Y 372.0f
#endif
#define UP_DOT_X 64.0f
#define UP_DOT_R 26.0f
#define UP_TX 104.0f
#define UP_ROW1 128.0f      // a row's dot; its two lines 12 px above and 18 px below
#define UP_ROW2 206.0f
#define UP_TRACK_X 28.0f
#define UP_TRACK_W (HALO_W - 2 * UP_TRACK_X)
#define UP_TRACK_H 90.0f
#define UP_KNOB_R (UP_TRACK_H / 2 - 8)
#define UP_MAX (UP_TRACK_W - UP_TRACK_H)  // how far the knob goes

#define UP_IT 16
static HaloItem *up_it;
static int up_n;
#ifdef HAS_APPHEAD
static AppHead *up_head;
#endif
static float up_mid_24, up_mid_20, up_mid_ic26, up_mid_ic34, up_mid_title;
static HaloSpring up_kx;  // the knob: 0 … UP_MAX
static HaloSpringK K_UP;
static bool up_held;
static float up_off;
static uint32_t up_go_ms;  // carried to the end: when it restarts (0 — not yet)
static char up_l1[48], up_l2[64];  // (UTF-8: a Russian letter 2 bytes)
#define UP_TR(en, ru) TR(FL_UPDSET, en, ru)  // the screen's words in its language (lang.h)

static void updset_build() {
#ifdef __EMSCRIPTEN__
  void *m = malloc(UP_IT * sizeof(HaloItem));
#else
  void *m = heap_caps_malloc(UP_IT * sizeof(HaloItem), MALLOC_CAP_SPIRAM);  // (PSRAM: the internal memory is the visits')
#endif
  if (!m) return;
  up_it = (HaloItem *)m;
  for (int i = 0; i < UP_IT; i++) new (&up_it[i]) HaloItem();
  K_UP = halo_spring(HALO_M3_FAST);
  up_mid_24 = halo_text_mid(gl_t24, "Firmware Slide to update 0123456789");
  up_mid_20 = halo_text_mid(gl_t20, "rev 0123456789 Dec");
  up_mid_ic26 = halo_text_mid(gl_up_ic26, UP_IC_CHIP);
  up_mid_ic34 = halo_text_mid(gl_up_ic34, UP_IC_DOWN);
  up_mid_title = halo_text_mid(gl_title, "Update");
  // What is on the watch: the version, the revision and when the studio loaded it ("2026-12-12T14:05")
#ifndef __EMSCRIPTEN__
  snprintf(up_l1, sizeof up_l1, UP_TR("Firmware %s", "Прошивка %s"), POPKA_VERSION);
#endif
}
static void updset_enter() {
  halo_spring_set(up_kx, 0);
  up_held = false, up_go_ms = 0;
#ifndef __EMSCRIPTEN__  // (the loaded hour as the clock has it: 24 or 12 hours — fc_h24, the editor's Time)
  static const char *const MON[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  int y, mo, d, h, mi;
  if (sscanf(POPKA_LOADED, "%d-%d-%dT%d:%d", &y, &mo, &d, &h, &mi) == 5 && mo >= 1 && mo <= 12) {
#if HAS_LANG
    if (lang_ru(FL_UPDSET)) {  // «сборка 86 · 28 авг, 08:28» (the 24 hours: Russian has no AM / PM)
      char m[8];
      snprintf(m, sizeof m, "%s", RU_MON3[mo - 1]), lang_lower(m);
      snprintf(up_l2, sizeof up_l2, "сборка %d \xC2\xB7 %d %s, %02d:%02d", (int)POPKA_REV, d, m, h, mi);
      return;
    }
#endif
    snprintf(up_l2, sizeof up_l2, "rev %d \xC2\xB7 %d %s, %02d:%02d", (int)POPKA_REV, d, MON[mo - 1], fc_h24 ? h : h % 12 ? h % 12 : 12, mi);
  } else snprintf(up_l2, sizeof up_l2, UP_TR("rev %d", "сборка %d"), (int)POPKA_REV);
#endif
}

// Why the slider can't be used now (nullptr — it can)
static const char *up_blocked() {
#ifndef __EMSCRIPTEN__
  if (!um_version()) return UP_TR("Load by cable once", "Сначала по кабелю");
#endif
  const HaloBattery b = halo_battery();
  if (b.ok && b.present && b.percent >= 0 && b.percent < UP_MIN_PCT && !b.usb) return UP_TR("Charge to 15% first", "Нужно 15% заряда");
  return nullptr;
}
static inline float up_knob_x() { return UP_TRACK_X + UP_TRACK_H / 2 + up_kx.x; }

static void updset_update(float dt) {
  HaloFinger &f = halo_finger;
  const float cy = UP_TRACK_Y + UP_TRACK_H / 2;
  if (up_go_ms) {  // "Restarting" is on the screen: then into the updater
    if ((int32_t)(halo_ms() - up_go_ms) >= 0) {
      up_go_ms = 0;
#ifndef __EMSCRIPTEN__
      um_go("Settings \xE2\x80\xBA Update");  // (comes back only when it can't: the knob slides back)
#endif
      up_kx.target = 0;
    }
    halo_spring_run(up_kx, K_UP, dt);
    return;
  }
  if (f.pressed && !f.owner && !up_blocked() && fabsf(f.y - cy) < UP_TRACK_H / 2 + 10 &&
      fabsf(f.x - up_knob_x()) < UP_KNOB_R + 18 && halo_finger_claim(&up_kx))
    up_held = true, up_off = f.x - up_knob_x();
  if (up_held) {
    if (f.down) {
      float k = f.x - up_off - UP_TRACK_X - UP_TRACK_H / 2;
      k = k < 0 ? 0 : k > UP_MAX ? UP_MAX : k;
      halo_spring_set(up_kx, k);
      if (k >= UP_MAX - 2) up_held = false, up_go_ms = halo_ms() + 400;  // (the end: a moment of "Restarting")
    } else {
      up_held = false, up_kx.target = 0;
    }
  }
  if (!up_held) halo_spring_run(up_kx, K_UP, dt);
}

static HaloItem &up_shape(int kind, float x, float y, float w, float h, float r, uint32_t c) {
  HaloItem &it = up_it[up_n++];
  it.kind = kind, it.x = x, it.y = y, it.w = w, it.h = h, it.r = r, it.scale = 1, it.color = c, it.alpha = 1;
  it.on_black = true, it.on = nullptr;
  return it;
}
static HaloItem &up_text(const HaloFont &f, const char *s, float mid, int align, float x, float y, uint32_t c, float a,
                         const HaloItem *on) {
  HaloItem &it = up_it[up_n++];
  gl_text_mid(it, f, s, mid, x, y, 1, c, a, on);
  it.align = align, it.on_black = on == &halo_black;
  return it;
}
static void up_row(float y, const char *ic, const char *l1, const char *l2) {
  HaloItem &c = up_shape(HI_CIRCLE, UP_DOT_X, y, 0, 0, UP_DOT_R, UP_ACC);
  up_text(gl_up_ic26, ic, up_mid_ic26, 1, UP_DOT_X, y, UP_INK, 1, &c);
  up_text(gl_t24, l1, up_mid_24, 0, UP_TX, y - 12, GL_TEXT, 1, &halo_black);
  up_text(gl_t20, l2, up_mid_20, 0, UP_TX, y + 18, GL_DIM, 1, &halo_black);
}

static void updset_layout(const HaloView &v) {
  if (!up_it) return;
  up_n = 0;
#ifdef HAS_APPHEAD
  static AppHead head;  // the top line: the gallery's (apphead.h)
  ah_layout(head, UP_TR("Update", "Обновление"), 0, 1, v);
  up_head = &head;
#else
  up_text(gl_title, UP_TR("Update", "Обновление"), up_mid_title, 0, 52, 80, GL_TEXT, 1, &halo_black);
#endif
#ifdef __EMSCRIPTEN__  // (the studio's made-up numbers, in the screen's language: the page can switch it any time)
  up_row(UP_TOP + UP_ROW1, UP_IC_CHIP, UP_TR("Firmware 3.6", "Прошивка 3.6"),
         UP_TR("rev 86 \xC2\xB7 28 Aug, 08:28", "сборка 86 \xC2\xB7 28 авг, 08:28"));
#else
  up_row(UP_TOP + UP_ROW1, UP_IC_CHIP, up_l1, up_l2);
#endif
#if defined(UM_NET)
  up_row(UP_TOP + UP_ROW2, UP_IC_WIFI, UP_TR("Studio on Wi-Fi", "Студия по Wi-Fi"), UM_NET);
#elif defined(__EMSCRIPTEN__)
  up_row(UP_TOP + UP_ROW2, UP_IC_WIFI, UP_TR("Studio on Wi-Fi", "Студия по Wi-Fi"), UP_TR("Home Wi-Fi", "Домашний Wi-Fi"));
#else
  up_row(UP_TOP + UP_ROW2, UP_IC_WIFI, UP_TR("Studio on Wi-Fi", "Студия по Wi-Fi"), UP_TR("the computer's network", "сеть компьютера"));
#endif
  // The track, its words (they fade as the knob goes), the knob
  const char *why = up_blocked();
  const float cy = UP_TRACK_Y + UP_TRACK_H / 2, k = halo_clamp01(up_kx.x * (1.0f / UP_MAX));
  HaloItem &t = up_shape(HI_RRECT, UP_TRACK_X + UP_TRACK_W / 2, cy, UP_TRACK_W, UP_TRACK_H, UP_TRACK_H / 2, why ? UP_PILL : UP_TRACK);
  const float tx = UP_TRACK_X + UP_TRACK_H + (UP_TRACK_W - UP_TRACK_H) / 2;
  if (up_go_ms) up_text(gl_t24, UP_TR("Restarting", "Перезапуск"), up_mid_24, 1, UP_TRACK_X + UP_TRACK_W / 2 - UP_TRACK_H / 2, cy, GL_TEXT, 1, &t);
  else if (why) up_text(gl_t24, why, up_mid_24, 1, tx, cy, UP_WARN, 1, &t);
  else up_text(gl_t24, UP_TR("Slide to update", "Сдвиг — обновить"), up_mid_24, 1, tx, cy, GL_DIM, halo_clamp01(1 - k * 1.6f), &t);
  HaloItem &kn = up_shape(HI_CIRCLE, up_knob_x(), cy, 0, 0, UP_KNOB_R, why ? UP_OFF : UP_ACC);
  kn.on_black = false, kn.on = &t;
  up_text(gl_up_ic34, UP_IC_DOWN, up_mid_ic34, 1, up_knob_x(), cy, UP_INK, 1, &kn);
  for (int i = up_n; i < UP_IT; i++) {  // the rest: hidden, set afresh
    HaloItem &it = up_it[i];
    it.kind = HI_CIRCLE, it.x = CX, it.y = CY, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  for (int i = 0; i < UP_IT; i++) halo_view_commit(up_it[i], v);
}
static void updset_draw() {
  if (!up_it) return;
  for (int i = 0; i < up_n; i++)
    if (up_it[i].alpha > 0) halo_item_draw(up_it[i]);
#ifdef HAS_APPHEAD
  if (up_head) ah_draw(*up_head);
#endif
}
// The gallery tile's number (gallery_value.h): the firmware's version ("3.6"); a version that isn't numbers — a dash
static void updset_value(char *out, int n) {
#ifdef __EMSCRIPTEN__
  snprintf(out, n, "3.6");
#else
  if (POPKA_VERSION[0] >= '0' && POPKA_VERSION[0] <= '9') snprintf(out, n, "%s", POPKA_VERSION);
  else snprintf(out, n, "\xE2\x80\x94");
#endif
}
