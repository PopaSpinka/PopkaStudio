// themeset.h — Theme's screen on the watch (9 Dec 2026, the user: "in the gallery's Display — no colour there, just
// whether it turns on by the schedule and when, and the same on / off button as in the quick settings").
// One sheet, Always On's look (aodset.h: its pills, chips, colours and fonts — the look the user picked 6 Dec 2026):
//   the pill One colour with its switch — the theme now;
//   the pill Schedule with its switch (off — the rows under it stay, dimmed);
//   rows of chips: From (18 … 22 h), To (5 … 9 h), Days (Every day / Weekdays / Weekends).
// A time the editor set that is not among the chips lights none of them. The values are theme.h's (theme_get /
// theme_change — kept in flash there). Its items are its own, in PSRAM (aodset's helpers draw into whichever sheet's
// items are set: ao_it, ao_hit). A layer of a screen of its own (FL_THEMESET): the editor puts it into Gallery ›
// Settings › Display when System → Theme is turned on.
// Included from settings.h after aodset.h.
#pragma once

#define TS_IT 56
#define TS_HITS 16
static HaloItem *ts_it;
#ifdef HAS_APPHEAD
static AppHead *ts_head;  // its top line (apphead.h)
#endif
static AoHit ts_hit[TS_HITS];
static int ts_n, ts_nhit, ts_armed = -1;
static float ts_pos, ts_vel, ts_from, ts_max;
static bool ts_drag;

static const uint8_t TS_FROM[5] = {18, 19, 20, 21, 22}, TS_TO[5] = {5, 6, 7, 8, 9}, TS_DAYS[3] = {127, 62, 65};
static const char *const TS_FROM_24[5] = {"18:00", "19:00", "20:00", "21:00", "22:00"};
static const char *const TS_FROM_12[5] = {"6 PM", "7 PM", "8 PM", "9 PM", "10 PM"};
static const char *const TS_TO_24[5] = {"5:00", "6:00", "7:00", "8:00", "9:00"};
static const char *const TS_TO_12[5] = {"5 AM", "6 AM", "7 AM", "8 AM", "9 AM"};
static const char *const TS_DAYS_S[3] = {"Every day", "Weekdays", "Weekends"};
static const char *const TS_DAYS_RU[3] = {"Все дни", "Будни", "Выходные"};
#define TS_TR(en, ru) TR(FL_THEMESET, en, ru)  // the screen's words in its language (lang.h)

static void themeset_build() {
#ifdef __EMSCRIPTEN__
  void *m = malloc(TS_IT * sizeof(HaloItem));
#else
  void *m = heap_caps_malloc(TS_IT * sizeof(HaloItem), MALLOC_CAP_SPIRAM);
#endif
  if (!m) return;
  ts_it = (HaloItem *)m;
  for (int i = 0; i < TS_IT; i++) new (&ts_it[i]) HaloItem();
}
static void themeset_enter() {
  ts_pos = ts_vel = 0, ts_drag = false, ts_armed = -1;
}
static int ts_hit_at(float x, float y) {
  y += ts_pos;
  for (int i = 0; i < ts_nhit; i++) {
    const AoHit &h = ts_hit[i];
    if (x > h.x - 4 && x < h.x + h.w + 4 && y > h.y - 4 && y < h.y + h.h + 4) return i;
  }
  return -1;
}
static void themeset_update(float dt) {  // (the sheet's finger and glide: aodset_update's, on this sheet's own numbers)
  HaloFinger &f = halo_finger;
  if (f.pressed) ts_armed = f.owner ? -1 : ts_hit_at(f.x0, f.y0), ts_from = ts_pos, ts_vel = 0;
  if (f.down && f.dragging && !f.horiz && (ts_drag || f.drag_start) && halo_finger_claim(&ts_pos)) {
    ts_drag = true, ts_armed = -1;
    float p = ts_from - (f.y - f.y0);
    if (p < 0) p *= 0.4f;
    else if (p > ts_max) p = ts_max + (p - ts_max) * 0.4f;
    ts_pos = p;
  }
  if (f.dragging) ts_armed = -1;
  if (f.released && ts_drag) ts_drag = false, ts_vel = -f.vy;
  if (f.tap && ts_armed >= 0 && ts_armed < ts_nhit) {
    const AoHit &h = ts_hit[ts_armed];
    theme_change(h.key, h.key == TH_ON || h.key == TH_SCHED ? !theme_get(h.key) : h.val);
  }
  if (!f.down) {
    ts_armed = -1;
    if (!ts_drag) {
      ts_pos += ts_vel * dt, ts_vel *= expf(-4.0f * dt);
      if (fabsf(ts_vel) < 20) ts_vel = 0;
      const float end = ts_pos < 0 ? 0 : ts_pos > ts_max ? ts_max : ts_pos;
      if (end != ts_pos) ts_vel *= 0.5f, ts_pos += (end - ts_pos) * fminf(1, 14 * dt);
      if (fabsf(end - ts_pos) < 0.3f) ts_pos = end;
    }
  }
}
static void themeset_layout(const HaloView &v) {
  if (!ts_it) return;
  HaloItem *const it0 = ao_it;  // aodset's helpers: into this sheet's items and hits, then back
  AoHit *const hit0 = ao_hit;
  const int n0 = ao_n, nhit0 = ao_nhit;
  ao_it = ts_it, ao_hit = ts_hit, ao_n = 0, ao_nhit = 0;
  const float o = ts_pos;
  const bool sched = theme_get(TH_SCHED);
  const float a = sched ? 1 : AO_DIM_A;
#ifdef HAS_APPHEAD
  static AppHead head;  // (the watch held wide: the gallery's top line — apphead.h)
  ah_layout(head, TS_TR("Theme", "Тема"), o, 1, v);
  ts_head = &head;
#else
  ao_text(gl_title, TS_TR("Theme", "Тема"), ao_mid_title, 0, AO_TITLE_X, AO_TITLE_Y - o, GL_TEXT, 1, &halo_black);
#endif
  float y = AO_TOP;
  ao_pill(y, o, AO_IC[4], TS_TR("One colour", "Один цвет"), theme_get(TH_ON), 1, TH_ON);
  y += AO_PILL_STEP;
  ao_pill(y, o, AO_IC[1], TS_TR("Schedule", "Расписание"), sched, 1, TH_SCHED);
  y += 84;
  int sel = -1;
  for (int i = 0; i < 5; i++) if (th_from == TS_FROM[i] * 60) sel = i;
  const bool h24 = fc_h24 || lang_ru(FL_THEMESET);  // (Russian has no AM / PM: its hours are 24)
  ao_chips(y, o, TS_TR("From", "С"), 5, h24 ? TS_FROM_24 : TS_FROM_12, sel, nullptr, TH_FROM, TS_FROM, a);
  sel = -1;
  for (int i = 0; i < 5; i++) if (th_to == TS_TO[i] * 60) sel = i;
  ao_chips(y, o, TS_TR("To", "До"), 5, h24 ? TS_TO_24 : TS_TO_12, sel, nullptr, TH_TO, TS_TO, a);
  sel = -1;
  for (int i = 0; i < 3; i++) if (th_days == TS_DAYS[i]) sel = i;
  ao_chips(y, o, TS_TR("Days", "Дни"), 3, TS_TR(TS_DAYS_S, TS_DAYS_RU), sel, nullptr, TH_DAYS, TS_DAYS, a);
  ts_max = fmaxf(0, y + 6 - HALO_H);
  ts_n = ao_n < TS_IT ? ao_n : TS_IT, ts_nhit = ao_nhit < TS_HITS ? ao_nhit : TS_HITS;
  ao_it = it0, ao_hit = hit0, ao_n = n0, ao_nhit = nhit0;
  for (int i = ts_n; i < TS_IT; i++) {  // the rest: hidden, set afresh
    HaloItem &it = ts_it[i];
    it.kind = HI_CIRCLE, it.x = CX, it.y = CY, it.r = 0, it.scale = 1, it.alpha = 0, it.on_black = true, it.on = nullptr;
  }
  for (int i = 0; i < TS_IT; i++) {
    HaloItem &it = ts_it[i];
    if (i < ts_n && (it.y < -60 || it.y > HALO_H + 60)) it.alpha = 0;
    halo_view_commit(it, v);
  }
}
static void themeset_draw() {
  if (!ts_it) return;
  for (int i = 0; i < ts_n; i++)
    if (ts_it[i].alpha > 0) halo_item_draw(ts_it[i]);
#ifdef HAS_APPHEAD
  if (ts_head) ah_draw(*ts_head);
#endif
}
