// phone.h — Phone: the watch and its phone (the user, 2 Dec 2026: "a Connections screen — a Pair and Unpair button, and
// it shows whether the phone is linked: an easy way to connect a new device"; web/mockups/watch206-connect.html, take E —
// steps). Three states, by wxble.h's wxb_pair_state():
//   no phone — the three steps to do on the phone, the button Pair;
//   looking  — steps 1 and 2 ticked, a bar of the 120 s window and the time left, the button Cancel;
//   paired   — a big tick, "Paired with iPhone", when the phone answered last, the button Unpair (a second tap within
//              3 s does it: Unpair is not undone from the watch alone).
// A layer of a screen of its own (FL_PHONE), as Pomodoro: the editor adds its card to the gallery when System → App is
// turned on. Three glasses: the 2.06 held tall (410 x 502), held wide (502 x 410), the round boards (466).
// Included from settings.h (before wxble.h — its functions are named here first).
#pragma once

static int wxb_pair_state();
static int wxb_pair_left_s();
static int wxb_since_min();
static int wxb_pair_fails();
static void wxb_pair();
static void wxb_pair_cancel();
static void wxb_unpair();

// Its own fonts (studio.py PHONE_FONTS: only in a firmware with this layer): the button's and the paired line's words,
// the ticks
extern const HaloFont gl_ph_t28, gl_ph_ic22, gl_ph_ic60;
#define PH_CHECK "\xEF\x80\x8C"  // Font Awesome's check (0xF00C)

#define PH_OK 0x7FD49B      // done, linked
#define PH_OK_INK 0x06210F
#define PH_ACC 0xA8C7FA     // Pair
#define PH_ACC_INK 0x0B1B33
#define PH_BAD 0xFF8A80     // Unpair
#define PH_PILL 0x26292D
#define PH_TRACK 0x232428
#define PH_WINDOW_S 120.0f  // (wxble.h WXB_PAIR_S)

// ---------- Places (the mockup's numbers; a text's y — its letters' middle) ----------
#if defined(HALO_ROUND)  // 466: everything about the middle
#define PH_TITLE_AL 1
#define PH_TITLE_X CX
#define PH_TITLE_Y HALO_SZ(92.0f)
#define PH_STEP_X HALO_SZ(118.0f)
#define PH_STEP_Y HALO_SZ(168.0f)
#define PH_STEP_DY HALO_SZ(54.0f)
#define PH_BAR_X HALO_SZ(123.0f)
#define PH_BAR_W HALO_SZ(220.0f)
#define PH_BAR_Y HALO_SZ(313.0f)
#define PH_BAR_H HALO_SZ(6.0f)
#define PH_TIME_AL 1
#define PH_TIME_X CX
#define PH_TIME_Y HALO_SZ(420.0f)
#define PH_BTN_W HALO_SZ(250.0f)
#define PH_BTN_H HALO_SZ(60.0f)
#define PH_BTN_Y HALO_SZ(362.0f)
#define PH_OK_X CX
#define PH_OK_Y HALO_SZ(166.0f)
#define PH_OK_R HALO_SZ(52.0f)
#define PH_L_AL 1
#define PH_L_X CX
#define PH_L1_Y HALO_SZ(252.0f)
#define PH_L2_Y HALO_SZ(288.0f)
#elif defined(HALO_WATCH_WIDE)  // 502 x 410: the time by the title, the tick at the left of its words
#define PH_TITLE_AL 0
#define PH_TITLE_X WATCH_X(54.0f)
#define PH_TITLE_Y WATCH_Y(76.0f)
#define PH_STEP_X WATCH_X(72.0f)
#define PH_STEP_Y WATCH_Y(142.0f)
#define PH_STEP_DY WATCH_Y(52.0f)
#define PH_BAR_X WATCH_X(54.0f)
#define PH_BAR_W (W - WATCH_X(108.0f))
#define PH_BAR_Y WATCH_Y(290.0f)
#define PH_BAR_H WATCH_Y(8.0f)
#define PH_TIME_AL 2
#define PH_TIME_X (W - WATCH_X(54.0f))
#define PH_TIME_Y (PH_BAR_Y - WATCH_Y(26.0f))  // (over the bar's right end: the top line's right is the clock's — apphead.h)
#define PH_BTN_W (W - WATCH_X(88.0f))
#define PH_BTN_H WATCH_Y(62.0f)
#define PH_BTN_Y WATCH_Y(347.0f)
#define PH_OK_X WATCH_X(112.0f)
#define PH_OK_Y WATCH_Y(196.0f)
#define PH_OK_R WATCH_X(54.0f)
#define PH_L_AL 0
#define PH_L_X WATCH_X(192.0f)
#define PH_L1_Y WATCH_Y(180.0f)
#define PH_L2_Y WATCH_Y(218.0f)
#else  // the 2.06 held tall, 410 x 502
#define PH_TITLE_AL 0
#define PH_TITLE_X 52.0f
#define PH_TITLE_Y 80.0f
#define PH_STEP_X 70.0f
#define PH_STEP_Y 160.0f
#define PH_STEP_DY 60.0f
#define PH_BAR_X 52.0f
#define PH_BAR_W (W - 104.0f)
#define PH_BAR_Y 334.0f
#define PH_BAR_H 8.0f
#define PH_TIME_AL 2
#define PH_TIME_X (W - 52.0f)
#define PH_TIME_Y 362.0f
#define PH_BTN_W (W - 88.0f)
#define PH_BTN_H 70.0f
#define PH_BTN_Y 431.0f
#define PH_OK_X CX
#define PH_OK_Y 206.0f
#define PH_OK_R 60.0f
#define PH_L_AL 1
#define PH_L_X CX
#define PH_L1_Y 304.0f
#define PH_L2_Y 342.0f
#endif
#define PH_STEP_R 20.0f
#define PH_STEP_TX 34.0f  // from a step's circle to its words

#define PH_IT 20
#if defined(HALO_BOARD_AMOLED206) && !defined(__EMSCRIPTEN__)
#ifndef ITEMS_PSRAM
#define ITEMS_PSRAM
#include <new>
// (the 2.06, 9 Dec 2026, the firmware's review: the items in the PSRAM, made at the first layout — the internal memory
// is the phone's visits' and the voice's. The PSRAM joins the heap in setup(): not a static array there)
template <int N> static HaloItem *items_psram() {
  HaloItem *q = (HaloItem *)heap_caps_malloc(sizeof(HaloItem) * N, MALLOC_CAP_SPIRAM);
  if (!q) abort();
  for (int i = 0; i < N; i++) new (&q[i]) HaloItem();
  return q;
}
#endif
static HaloItem *ph_it;  // (2.3 KB in the PSRAM, made at the first layout)
#else
static HaloItem ph_it[PH_IT];
#endif
static int ph_n;
static Press ph_press;
static HaloSpring ph_in;      // a state just shown: 0 → 1
static HaloSpringK K_PH;
static int ph_state = -1;     // the state on screen
static bool ph_armed;
static uint32_t ph_sure_ms;   // Unpair tapped once: till when the second tap does it (0 — not asked)
static float ph_mid_title, ph_mid_24, ph_mid_28, ph_mid_ic22, ph_mid_ic60;
static char ph_time_s[8], ph_line_s[64];  // (UTF-8: a Russian letter 2 bytes)
static const char *const PH_STEPS[3] = {"Open PopkaWatch", "Tap Pair here", "Pick this watch"};
static const char *const PH_STEPS_RU[3] = {"Открыть PopkaWatch", "Связать на часах", "Выбрать эти часы"};
#define PH_TR(en, ru) TR(FL_PHONE, en, ru)  // the screen's words in its language (lang.h)
static const char *const PH_NUM[3] = {"1", "2", "3"};

static void phone_build() {
  K_PH = halo_spring(HALO_M3X_FAST);
  halo_spring_set(ph_in, 1);
  ph_mid_title = halo_text_mid(gl_title, "Pair a phone");
  ph_mid_24 = halo_text_mid(gl_t24, "Open PopkaWatch 0123456789");
  ph_mid_28 = halo_text_mid(gl_ph_t28, "Paired with iPhone");
  ph_mid_ic22 = halo_text_mid(gl_ph_ic22, PH_CHECK);
  ph_mid_ic60 = halo_text_mid(gl_ph_ic60, PH_CHECK);
}
static bool ph_busy() { return wxb_pair_state() == 1; }  // looking for a phone: the screen stays up (power.h)

static void phone_enter() {
  ph_armed = false, ph_sure_ms = 0;
  ph_state = wxb_pair_state();
  halo_spring_set(ph_in, 1);
}

static bool ph_btn_hit(float x, float y) {
  return fabsf(x - CX) < PH_BTN_W / 2 + 8 && fabsf(y - PH_BTN_Y) < PH_BTN_H / 2 + 10;
}
static void phone_update(float dt) {
  HaloFinger &f = halo_finger;
  const int st = wxb_pair_state();
  if (st != ph_state) ph_state = st, ph_sure_ms = 0, ph_armed = false, halo_spring_set(ph_in, 0);  // (the new state fades in)
  ph_in.target = 1;
  halo_spring_run(ph_in, K_PH, dt);
  if (ph_sure_ms && (int32_t)(halo_ms() - ph_sure_ms) > 0) ph_sure_ms = 0;
  if (f.pressed && !f.owner) ph_armed = ph_btn_hit(f.x0, f.y0);
  if (f.dragging) ph_armed = false;
  if (f.tap && ph_armed) {
    if (st == 0) wxb_pair();
    else if (st == 1) wxb_pair_cancel();
    else if (ph_sure_ms) ph_sure_ms = 0, wxb_unpair();
    else ph_sure_ms = halo_ms() + 3000;
  }
  press_update(ph_press, ph_armed && f.down, dt);
  if (!f.down) ph_armed = false;
}

static HaloItem &ph_shape(int kind, float x, float y, float w, float h, float r, uint32_t c) {
  HaloItem &it = ph_it[ph_n++];
  it.kind = kind, it.x = x, it.y = y, it.w = w, it.h = h, it.r = r, it.scale = 1, it.color = c, it.alpha = 1;
  it.on_black = true, it.on = nullptr;
  return it;
}
static HaloItem &ph_text(const HaloFont &f, const char *s, float mid, int align, float x, float y, uint32_t c, const HaloItem *on) {
  HaloItem &it = ph_it[ph_n++];
  gl_text_mid(it, f, s, mid, x, y, 1, c, 1, on);
  it.align = align, it.on_black = on == &halo_black;
  return it;
}
static uint32_t ph_mix(uint32_t a, uint32_t b, float k) {
  uint32_t out = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    const float ca = (a >> sh) & 255, cb = (b >> sh) & 255;
    out |= (uint32_t)lroundf(ca + (cb - ca) * k) << sh;
  }
  return out;
}

#ifdef HAS_APPHEAD
static AppHead *ph_head;
#endif
static void phone_layout(const HaloView &view) {
#if defined(HALO_BOARD_AMOLED206) && !defined(__EMSCRIPTEN__)
  if (!ph_it) ph_it = items_psram<PH_IT>();
#endif
  ph_n = 0;
  const int st = ph_state < 0 ? wxb_pair_state() : ph_state;
  const float in = halo_clamp01(ph_in.x), pr = halo_clamp01(ph_press.s.x);
  HaloView v = view;  // a state just shown: from 97 % and transparent
  v.a *= in, v.s *= 0.97f + 0.03f * in;
  const bool sure = st == 2 && ph_sure_ms;
#ifdef HAS_APPHEAD
  static AppHead head;  // the top line: the gallery's (apphead.h)
  ah_layout(head, st != 2 ? PH_TR("Pair a phone", "Связь с телефоном") : PH_TR("Phone", "Телефон"), 0, 1, view);
  ph_head = &head;
#endif
  if (st != 2) {  // the steps
#ifndef HAS_APPHEAD
    ph_text(gl_title, PH_TR("Pair a phone", "Связь с телефоном"), ph_mid_title, PH_TITLE_AL, PH_TITLE_X, PH_TITLE_Y, GL_TEXT, &halo_black);
#endif
    for (int i = 0; i < 3; i++) {
      const bool done = st == 1 && i < 2;
      const float y = PH_STEP_Y + PH_STEP_DY * i;
      HaloItem &c = ph_shape(HI_CIRCLE, PH_STEP_X, y, 0, 0, PH_STEP_R, done ? PH_OK : PH_PILL);
      if (done) ph_text(gl_ph_ic22, PH_CHECK, ph_mid_ic22, 1, PH_STEP_X, y, PH_OK_INK, &c);
      else ph_text(gl_t24, PH_NUM[i], ph_mid_24, 1, PH_STEP_X, y, GL_TEXT, &c);
      ph_text(gl_t24, PH_TR(PH_STEPS, PH_STEPS_RU)[i], ph_mid_24, 0, PH_STEP_X + PH_STEP_TX, y, done ? GL_DIM : GL_TEXT, &halo_black);
    }
    if (st == 1) {  // the window: how much of it is gone, the time left
      const int left = wxb_pair_left_s();
      const float k = halo_clamp01(1 - left / PH_WINDOW_S), fw = fmaxf(PH_BAR_H, PH_BAR_W * k);
      ph_shape(HI_RRECT, PH_BAR_X + PH_BAR_W / 2, PH_BAR_Y, PH_BAR_W, PH_BAR_H, PH_BAR_H / 2, PH_TRACK);
      ph_shape(HI_RRECT, PH_BAR_X + fw / 2, PH_BAR_Y, fw, PH_BAR_H, PH_BAR_H / 2, PH_ACC);
      snprintf(ph_time_s, sizeof ph_time_s, "%d:%02d", left / 60, left % 60);
      ph_text(gl_t24, ph_time_s, ph_mid_24, PH_TIME_AL, PH_TIME_X, PH_TIME_Y, GL_DIM, &halo_black);
    }
  } else {  // paired: the big tick (grey — the phone has not answered for a while), when it answered last
    const int since = wxb_since_min();
    const bool lost = wxb_pair_fails() >= 2;
#ifdef HALO_ROUND
    ph_text(gl_t24, PH_TR("Phone", "Телефон"), ph_mid_24, 1, CX, HALO_SZ(76.0f), GL_DIM, &halo_black);
#elif defined(HAS_APPHEAD)
#else
    ph_text(gl_title, PH_TR("Phone", "Телефон"), ph_mid_title, PH_TITLE_AL, PH_TITLE_X, PH_TITLE_Y, GL_TEXT, &halo_black);
#endif
    HaloItem &c = ph_shape(HI_CIRCLE, PH_OK_X, PH_OK_Y, 0, 0, PH_OK_R, lost ? PH_PILL : PH_OK);
    ph_text(gl_ph_ic60, PH_CHECK, ph_mid_ic60, 1, PH_OK_X, PH_OK_Y, lost ? GL_DIM : PH_OK_INK, &c);
    if (sure) snprintf(ph_line_s, sizeof ph_line_s, "%s", PH_TR("Tap again to unpair", "Нажать ещё раз"));
    else if (lost) snprintf(ph_line_s, sizeof ph_line_s, "%s", PH_TR("Phone not answering", "Телефон молчит"));
    else if (since < 0) snprintf(ph_line_s, sizeof ph_line_s, "%s", PH_TR("Waiting for the phone", "Ожидание телефона"));
    else if (since < 1) snprintf(ph_line_s, sizeof ph_line_s, "%s", PH_TR("Updated just now", "Связь только что"));
    else if (since < 60) snprintf(ph_line_s, sizeof ph_line_s, PH_TR("Updated %d min ago", "Связь %d мин назад"), since);
    else snprintf(ph_line_s, sizeof ph_line_s, PH_TR("Updated %d h ago", "Связь %d ч назад"), since / 60);
    ph_text(gl_ph_t28, PH_TR("Paired with iPhone", "Связан с iPhone"), ph_mid_28, PH_L_AL, PH_L_X, PH_L1_Y, GL_TEXT, &halo_black);
    ph_text(gl_t24, ph_line_s, ph_mid_24, PH_L_AL, PH_L_X, PH_L2_Y, sure ? PH_BAD : GL_DIM, &halo_black);
  }
  // The button, the whole width: Pair (filled), Cancel (quiet), Unpair (quiet, red words; asked again — filled red).
  // Pressed — a little smaller and lighter
  const uint32_t fill = st == 0 ? PH_ACC : sure ? PH_BAD : PH_PILL, ink = st == 0 ? PH_ACC_INK : sure ? 0x2B0B08 : st == 1 ? GL_TEXT : PH_BAD;
  const float bs = 1 - 0.04f * pr;
  HaloItem &b = ph_shape(HI_RRECT, CX, PH_BTN_Y, PH_BTN_W * bs, PH_BTN_H * bs, PH_BTN_H * bs / 2, ph_mix(fill, 0xFFFFFF, 0.12f * pr));
  HaloItem &bt = ph_text(gl_ph_t28, st == 0 ? PH_TR("Pair", "Связать") : st == 1 ? PH_TR("Cancel", "Отмена") : PH_TR("Unpair", "Отвязать"), ph_mid_28, 1, CX, PH_BTN_Y, ink, &b);
  bt.scale = bs;
  const int used = ph_n;
  for (int i = used; i < PH_IT; i++) {  // the rest: hidden, set afresh
    HaloItem &it = ph_it[i];
    it.kind = HI_CIRCLE, it.x = CX, it.y = CY, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  for (int i = 0; i < PH_IT; i++) halo_view_commit(ph_it[i], v);
}

static void phone_draw() {
  for (int i = 0; i < ph_n; i++) halo_item_draw(ph_it[i]);
#ifdef HAS_APPHEAD
  if (ph_head) ah_draw(*ph_head);
#endif
}
