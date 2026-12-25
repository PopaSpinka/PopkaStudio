// apphead.h — the top line of every app screen on a rectangular watch held wide (the 2.06 held wide, the 1.8, the 1.75 G
// as a rectangle; the user's rule of 12 Dec 2026): the gallery's — the screen's name at the left in the gallery's title
// font and place (gallery_rect.h: RG_FONT_TITLE at RG_TITLE_X, RG_TITLE_Y), the time at the right where the gallery's
// Top clock stands (wxscreen_rect.h: RW_TIME_R, RW_TIME_Y), the same size and colour. A new app draws no title or clock of
// its own: it calls ah_layout() with its name and its scroll, ah_draw() after its items (docs/popkawatch-apphead.md).
// As on the gallery: the name goes up with the app's page, the time goes up 24 dp and fades on its first 36 dp.
// Included from face.h after gallery.h and wxscreen.h (rg_text, wx_time), before settings.h and device.h (the apps).

#if defined(HALO_WATCH_WIDE)
#define HAS_APPHEAD 1
#define AH_X RG_TITLE_X                  // the name: its left end, its middle
#define AH_Y RG_TITLE_Y
#define AH_FONT RG_FONT_TITLE
#define AH_TIME_R RW_TIME_R              // the time: its right end, its middle
#define AH_TIME_Y RW_TIME_Y
#define AH_TIME_C 0xC9CACF               // the gallery's Top clock's colour (the PopkaWatch project's)
#define AH_BELOW (AH_Y + 30.0f)          // an app's first row may start here: under the line

// The time: the Top clock's 22 px in the letters' style — the rectangle's gl_r_t32, 22 px on a watch (studio.py:
// RECT_FONTS × 0.7); so is the name: the gallery's title, 25 px
extern const HaloFont gl_r_title, gl_r_t32;
#define AH_TIME_FONT gl_r_t32

struct AppHead {  // its two items live in PSRAM (made at its first frame): internal memory is the phone visits' (rule 16)
  HaloItem *it = nullptr;
};
static void ah_make(AppHead &h) {
  if (h.it) return;
#ifndef __EMSCRIPTEN__
  h.it = (HaloItem *)heap_caps_malloc(2 * sizeof(HaloItem), MALLOC_CAP_SPIRAM);
#endif
  if (!h.it) h.it = (HaloItem *)malloc(2 * sizeof(HaloItem));
  for (int i = 0; i < 2; i++) new (&h.it[i]) HaloItem();
}
static float ah_mid_name = -1, ah_mid_time = -1;  // (every name by one middle — AH_MID_TEXT: one line, whatever its letters)

// The name in the app's own language: its kind's (lang.h) — ah_layout(head, TR(FL_TIMER, "Timer", "Таймер"), …) or
// ah_name; the Russian no longer than fits the line (the time stands at its right)
#define ah_name(kind, en, ru) TR(kind, en, ru)
// Every frame, in the app's layout: its name, how far its page has gone up (o, px; 0 — at the top), its alpha; tk — the
// time's own (an app's button in its place, e.g. Timer's Done: the time gives way)
static void ah_layout(AppHead &h, const char *name, float o, float a, const HaloView &v, float tk = 1) {
  ah_make(h);
  HaloItem &nm = h.it[0], &tt = h.it[1];
  if (ah_mid_time < 0) ah_mid_name = halo_text_mid(AH_FONT, AH_MID_TEXT), ah_mid_time = halo_text_mid(AH_TIME_FONT, "0123456789:");
  rg_text(nm, AH_FONT, name, ah_mid_name, 0, AH_X, AH_Y - o, GL_TEXT, a, &halo_black);
  nm.on_black = true;
  halo_view_commit(nm, v);
  const float k = 1 - halo_clamp01(o / (36 * DP));
  rg_text(tt, AH_TIME_FONT, wx_time, ah_mid_time, 2, AH_TIME_R, AH_TIME_Y - 24 * DP * (1 - k), AH_TIME_C,
          k * tk > 0.02f ? k * tk * a : 0, &halo_black);
  tt.on_black = true;
  halo_view_commit(tt, v);
}
static void ah_hide(AppHead &h, const HaloView &v) {
  if (!h.it) return;
  h.it[0].alpha = h.it[1].alpha = 0;
  halo_view_commit(h.it[0], v), halo_view_commit(h.it[1], v);
}
static void ah_draw(const AppHead &h) {
  if (h.it) halo_item_draw(h.it[0]), halo_item_draw(h.it[1]);
}

// The apps that draw this line themselves: a Top clock layer on their screen stays hidden (wxscreen_rect.h). A new app
// with its own top line — here too
static inline bool ah_app(uint8_t k) {
  return k == FL_DISPLAY || k == FL_AODSET || k == FL_THEMESET || k == FL_UPDSET || k == FL_TIMER || k == FL_PHONE || k == FL_VACUUM ||
         k == FL_CHARGE || k == FL_BATTERY || k == FL_DEVICE || k == FL_FACEPICK;
}
static bool ah_owns(const FaceScreen &S) {
  for (int i = 0; i < S.n; i++)
    if (ah_app(S.layers[i].kind) && !S.layers[i].hidden) return true;
  return false;
}
#endif
