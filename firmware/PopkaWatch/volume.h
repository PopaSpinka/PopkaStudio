// volume.h — the speaker's volume and its screen, shared by the Music player and the Recorder (one speaker, one
// volume): HaloWatch's player's, one to one (moved here from player.h). The volume screen: "+" at the top, "−" at the
// bottom, the speaker in the middle; a tap elsewhere or 3 s idle — closed; it grows from 0.92 while the screen under it
// fades through. The level at the left edge (LevelIndicator: r 223, 142.8°…217.2° from 3 o'clock) shows with it and
// for 2.5 s after a change. 0..10, 6 at start (not saved).
// The owner screen: vol_enter() when it opens, vol_update(dt) first in its update (true — the volume screen took the
// finger), f = vol_layout(v) — how much of its own screen is seen, vol_draw() last; vol_open() — its volume button.
// vol_tick(dt) — once a frame (settings_tick). Included from settings.h before player.h and recorder.h.

#define VOL_PRIMARY 0xE9DDFF     // "+" and "−"
#define VOL_ON_SURFACE 0xF6EDFF  // the speaker
#define VOL_FILL 0xBAC3FF        // the level: the volume
#define VOL_TRACK 0x332E3C       // the level: the rest
#define VOL_BTN 0x4D3D76         // "+/−"
#define VOL_PLUS "\xEF\x81\xA7"     // Font Awesome (gl_ic24): plus, minus, volume-high
#define VOL_MINUS "\xEF\x81\xA8"
#define VOL_SPEAKER "\xEF\x80\xA8"

static int vol_level = 6;
static float vol_lvl = 0.6f, vol_from = 0.6f, vol_t = 9, vol_hide_in, vol_idle_in, vol_mid_i;
static HaloSpring vol_show, vol_screen;
static HaloSpringK K_EFFECT_FAST, K_EFFECT_SLOW;
static HaloEase EASE_VOL_SHARP;
static Press vol_btn[2];
static int vol_armed = -1;
static bool vol_active, vol_built;
static HaloItem vol_arc[2], vol_b[2], vol_b_ic[2], vol_ic;

// Volume 0..10 → the codec: 0 — silence, 1..10 — −40 … +6 dB in even steps for the ear (the codec's register is
// 0.5 dB a step, 0 dB = 0xBF; its top, +32 dB, only distorts music)
static int vol_codec(int vol) {
  if (vol <= 0) return 0;
  const float db = -40 + (vol - 1) * 46.0f / 9, reg = 0xBF + 2 * db;
  return (int)lroundf((reg + 1) * 100 / 256);
}
static void vol_set(int v) {
  vol_level = constrain(v, 0, 10);
  halo_audio_volume(vol_codec(vol_level));
  vol_from = vol_lvl, vol_t = 0;
  vol_show.target = 1, vol_hide_in = 2.5f;
}
static void vol_build() {
  if (vol_built) return;
  vol_built = true;
  K_EFFECT_FAST = halo_spring(halo_stiff(1400), 1);
  K_EFFECT_SLOW = halo_spring(halo_stiff(260), 1);
  halo_ease_make(EASE_VOL_SHARP, 0, 0, 0, 1);
  vol_mid_i = halo_text_mid(gl_ic24, VOL_SPEAKER);
  halo_audio_volume(vol_codec(vol_level));
  vol_lvl = vol_from = vol_level / 10.0f;
}
static bool vol_screen_up() { return vol_screen.target > 0.5f; }
static void vol_open() { vol_screen.target = 1, vol_idle_in = 3, vol_show.target = 0; }
// The volume screen goes — the level arc with it, fading as "+" and "−" do. A change holds the arc 2.5 s (a
// LevelIndicator alone: the quick settings' mute), and after the screen it hung at the edge with the buttons gone
// (13 Nov 2026, the user's find)
static void vol_close() { vol_screen.target = 0, vol_hide_in = -1, halo_spring_set(vol_show, 0); }
static void vol_enter() { vol_armed = -1; }

static void vol_tick(float dt) {
  const HaloFinger &f = halo_finger;
  for (int i = 0; i < 2; i++) press_update(vol_btn[i], f.down && vol_active && vol_screen_up() && vol_armed == i, dt);
  vol_active = false;  // vol_update sets it again while an owner screen is up
  halo_spring_run(vol_screen, K_EFFECT_FAST, dt);
  vol_t = fminf(vol_t + dt, 9);  // the level: 500 ms along (0, 0, 0, 1); the arc hides after 2.5 s
  vol_lvl = vol_from + (vol_level / 10.0f - vol_from) * halo_ease(EASE_VOL_SHARP, vol_t / 0.5f);
  vol_hide_in = fmaxf(vol_hide_in - dt, -1);
  if (vol_hide_in < 0) vol_show.target = 0;
  halo_spring_run(vol_show, vol_show.target > 0.5f ? K_EFFECT_FAST : K_EFFECT_SLOW, dt);
}

#ifdef HALO_ROUND
static bool vol_update(float dt) {
  HaloFinger &f = halo_finger;
  vol_active = true;
  if (!vol_screen_up()) return false;
  if (f.pressed) vol_armed = fabsf(f.x0 - CX) < HALO_SZ(66.0f) && fabsf(f.y0 - HALO_SZ(118.0f)) < HALO_SZ(54.0f) ? 0 : fabsf(f.x0 - CX) < HALO_SZ(66.0f) && fabsf(f.y0 - HALO_SZ(348.0f)) < HALO_SZ(54.0f) ? 1 : -1;
  if (f.dragging) vol_armed = -1;
  if (f.tap) {
    if (vol_armed >= 0) vol_set(vol_level + (vol_armed ? -1 : 1)), vol_idle_in = 3;
    else vol_close();
  }
  if ((vol_idle_in -= dt) < 0) vol_close();
  if (!f.down) vol_armed = -1;
  return true;
}

static float vol_layout(const HaloView &v) {
  const float vs = halo_clamp01(vol_screen.x);
  const float f_own = halo_clamp01(1 - vs / 0.4f), f_vol = halo_clamp01((vs - 0.4f) / 0.6f);  // fade through
  // The arc at the left edge (LevelIndicator), with the volume screen too
  const float va = fmaxf(vol_show.x, f_vol), a0 = (142.8f + 90) * HALO_PI / 180, A = 74.4f * HALO_PI / 180;
  const float g = 2.25f * HALO_PI / 180, a1 = a0 + A * halo_clamp01(vol_lvl);
  for (int i = 0; i < 2; i++) {
    HaloItem &it = vol_arc[i];
    const float from = i ? a1 + g : a0 + g, to = i ? a0 + A - g : a1 - g;
    it.kind = HI_ARC, it.x = CX, it.y = CX, it.r = HALO_SZ(223.0f), it.w = HALO_SZ(12.0f), it.scale = 1, it.a0 = from, it.a1 = to;
    it.color = i ? VOL_TRACK : VOL_FILL, it.alpha = va > 0.01f && to - from > 0.01f ? va : 0, it.on_black = true;
    halo_view_commit(it, v);
  }
  // The volume screen: "+" at the top, "−" at the bottom, the icon in the middle; grows from 0.92 (fade through)
  const float sc = 0.92f + 0.08f * f_vol;
  for (int i = 0; i < 2; i++) {
    const float p = halo_clamp01(vol_btn[i].s.x), my = CX + ((i ? HALO_SZ(348.0f) : HALO_SZ(118.0f)) - CX) * sc;
    HaloItem &b = vol_b[i];
    b.kind = HI_RRECT, b.x = CX, b.y = my, b.w = HALO_SZ(120.0f) * sc, b.h = HALO_SZ(96.0f) * sc, b.r = HALO_SZ(48.0f + (16.0f - 48.0f) * p) * sc, b.scale = 1;
    b.color = VOL_BTN, b.alpha = f_vol, b.on_black = true;
    halo_view_commit(b, v);
    gl_text_mid(vol_b_ic[i], gl_ic24, i ? VOL_MINUS : VOL_PLUS, vol_mid_i, CX, my, sc, VOL_PRIMARY, f_vol, sc == 1 ? &b : nullptr);
    halo_view_commit(vol_b_ic[i], v);
  }
  gl_text_mid(vol_ic, gl_ic24, VOL_SPEAKER, vol_mid_i, CX, CX, 1.6f * sc, VOL_ON_SURFACE, f_vol, nullptr);
  halo_view_commit(vol_ic, v);
  return f_own;
}
#elif defined(HALO_SQUARE) || defined(HALO_WATCH)
// The square (variant 3B of web/mockups/square-media.html), as on the watch: "+" over the speaker, "−" under it, the
// level as a bar along the left edge, filled from the bottom. The rectangular watch (variant 4A of watch206-media.html)
// — the same, by its height
#ifdef HALO_WATCH  // (the heights: WATCH_Y — the 2.06's, in proportion on a shorter watch)
#define VQ_PLUS_Y WATCH_Y(115.0f)
#define VQ_MINUS_Y WATCH_Y(387.0f)
#define VQ_BAR_X WATCH_SX(23.0f)
#define VQ_BAR_Y0 WATCH_Y(70.0f)
#define VQ_BAR_H WATCH_Y(362.0f)
#else
#define VQ_PLUS_Y 108.0f
#define VQ_MINUS_Y 372.0f
#define VQ_BAR_X 31.0f
#define VQ_BAR_Y0 90.0f
#define VQ_BAR_H 300.0f
#endif
static bool vol_update(float dt) {
  HaloFinger &f = halo_finger;
  vol_active = true;
  if (!vol_screen_up()) return false;
  if (f.pressed)
    vol_armed = fabsf(f.x0 - CX) < WATCH_SX(70) && fabsf(f.y0 - VQ_PLUS_Y) < WATCH_SY(58)    ? 0
                : fabsf(f.x0 - CX) < WATCH_SX(70) && fabsf(f.y0 - VQ_MINUS_Y) < WATCH_SY(58) ? 1
                                                                                            : -1;
  if (f.dragging) vol_armed = -1;
  if (f.tap) {
    if (vol_armed >= 0) vol_set(vol_level + (vol_armed ? -1 : 1)), vol_idle_in = 3;
    else vol_close();
  }
  if ((vol_idle_in -= dt) < 0) vol_close();
  if (!f.down) vol_armed = -1;
  return true;
}

static float vol_layout(const HaloView &v) {
  const float vs = halo_clamp01(vol_screen.x);
  const float f_own = halo_clamp01(1 - vs / 0.4f), f_vol = halo_clamp01((vs - 0.4f) / 0.6f);  // fade through
  const float sc = 0.92f + 0.08f * f_vol, lvl = halo_clamp01(vol_lvl), va = fmaxf(vol_show.x, f_vol);
  for (int i = 0; i < 2; i++) {  // the level: the track, then (over it) what is filled, from the bottom
    HaloItem &it = vol_arc[i];
    const float h = i ? fmaxf(WATCH_SX(10), VQ_BAR_H * lvl) : VQ_BAR_H;
    it.kind = HI_RRECT, it.x = VQ_BAR_X, it.y = VQ_BAR_Y0 + VQ_BAR_H - h / 2, it.w = WATCH_SX(10), it.h = h, it.r = WATCH_SX(5), it.scale = 1;
    it.color = i ? VOL_FILL : VOL_TRACK, it.alpha = va, it.on_black = !i, it.on = nullptr;
    halo_view_commit(it, v);
  }
  for (int i = 0; i < 2; i++) {
    const float p = halo_clamp01(vol_btn[i].s.x), my = CY + ((i ? VQ_MINUS_Y : VQ_PLUS_Y) - CY) * sc;
    HaloItem &b = vol_b[i];
    b.kind = HI_RRECT, b.x = CX, b.y = my, b.w = WATCH_SX(120) * sc, b.h = WATCH_SY(96) * sc;
    b.r = (WATCH_SY(48) + (WATCH_SY(16) - WATCH_SY(48)) * p) * sc, b.scale = 1;
    b.color = VOL_BTN, b.alpha = f_vol, b.on_black = true, b.on = nullptr;
    halo_view_commit(b, v);
    gl_text_mid(vol_b_ic[i], gl_ic24, i ? VOL_MINUS : VOL_PLUS, vol_mid_i, CX, my, 1.4f * sc, VOL_PRIMARY, f_vol, sc == 1 ? &b : nullptr);
    halo_view_commit(vol_b_ic[i], v);
  }
  gl_text_mid(vol_ic, gl_ic24, VOL_SPEAKER, vol_mid_i, CX, CY, 2.25f * sc, VOL_ON_SURFACE, f_vol, nullptr);
  halo_view_commit(vol_ic, v);
  return f_own;
}
#else
// The rectangle: the same screen laid out across — "−" at the left, "+" at the right, the speaker between them and the
// level as a bar under it
#ifdef HALO_P4_TALL  // (the 7″ board held tall, 600 wide: the buttons closer and narrower, the speaker still between them)
#define VOL_BTN_DX 190.0f
#define VOL_BTN_W 160.0f
#elif defined(HALO_WATCH_WIDE)  // (the watch held wide, 4B of web/mockups/watch206-wide3.html: two tall pills at the sides,
                               // the speaker between them, the level along the bottom)
#define VOL_BTN_DX 157.0f
#define VOL_BTN_W 120.0f
#define VOL_BTN_H 200.0f
#define VOL_BTN_R 60.0f
#define VOL_MID_Y (CY - 21)
#define VOL_BAR_Y 336.0f
#define VOL_BAR_W 374.0f
#else
#define VOL_BTN_DX 240.0f
#define VOL_BTN_W 200.0f
#endif
#ifndef VOL_BTN_H
#define VOL_BTN_H 140.0f
#define VOL_BTN_R 70.0f
#define VOL_MID_Y CY
#define VOL_BAR_Y (CY + 150)
#define VOL_BAR_W 480.0f
#endif
static bool vol_update(float dt) {
  HaloFinger &f = halo_finger;
  vol_active = true;
  if (!vol_screen_up()) return false;
  const bool in_y = fabsf(f.y0 - VOL_MID_Y) < VOL_BTN_H / 2 + 10;
  if (f.pressed) vol_armed = in_y && fabsf(f.x0 - (CX + VOL_BTN_DX)) < VOL_BTN_W / 2 + 10 ? 0 : in_y && fabsf(f.x0 - (CX - VOL_BTN_DX)) < VOL_BTN_W / 2 + 10 ? 1 : -1;
  if (f.dragging) vol_armed = -1;
  if (f.tap) {
    if (vol_armed >= 0) vol_set(vol_level + (vol_armed ? -1 : 1)), vol_idle_in = 3;
    else vol_close();
  }
  if ((vol_idle_in -= dt) < 0) vol_close();
  if (!f.down) vol_armed = -1;
  return true;
}

static float vol_layout(const HaloView &v) {
  const float vs = halo_clamp01(vol_screen.x);
  const float f_own = halo_clamp01(1 - vs / 0.4f), f_vol = halo_clamp01((vs - 0.4f) / 0.6f);  // fade through
  const float sc = 0.92f + 0.08f * f_vol, lvl = halo_clamp01(vol_lvl);
  for (int i = 0; i < 2; i++) {  // the level: the track, then (drawn over it) what is filled
    HaloItem &it = vol_arc[i];
    const float w = i ? fmaxf(14, VOL_BAR_W * lvl) : VOL_BAR_W;
    it.kind = HI_RRECT, it.x = CX - VOL_BAR_W / 2 + w / 2, it.y = VOL_BAR_Y, it.w = w, it.h = 14, it.r = 7, it.scale = 1;
    it.color = i ? VOL_FILL : VOL_TRACK, it.alpha = f_vol, it.on_black = !i, it.on = nullptr;
    halo_view_commit(it, v);
  }
  for (int i = 0; i < 2; i++) {
    const float p = halo_clamp01(vol_btn[i].s.x), mx = CX + (i ? -VOL_BTN_DX : VOL_BTN_DX) * sc;
    HaloItem &b = vol_b[i];
    b.kind = HI_RRECT, b.x = mx, b.y = VOL_MID_Y, b.w = VOL_BTN_W * sc, b.h = VOL_BTN_H * sc, b.r = (VOL_BTN_R + (28 - VOL_BTN_R) * p) * sc;
    b.scale = 1, b.color = VOL_BTN, b.alpha = f_vol, b.on_black = true, b.on = nullptr;
    halo_view_commit(b, v);
    gl_text_mid(vol_b_ic[i], gl_ic24, i ? VOL_MINUS : VOL_PLUS, vol_mid_i, mx, VOL_MID_Y, 1.8f * sc, VOL_PRIMARY, f_vol, nullptr);
    halo_view_commit(vol_b_ic[i], v);
  }
  gl_text_mid(vol_ic, gl_ic24, VOL_SPEAKER, vol_mid_i, CX, VOL_MID_Y, 3 * sc, VOL_ON_SURFACE, f_vol, nullptr);
  halo_view_commit(vol_ic, v);
  return f_own;
}
#endif
static void vol_draw() {
  for (auto &it : vol_arc) halo_item_draw(it);
  for (int i = 0; i < 2; i++) halo_item_draw(vol_b[i]), halo_item_draw(vol_b_ic[i]);
  halo_item_draw(vol_ic);
}
