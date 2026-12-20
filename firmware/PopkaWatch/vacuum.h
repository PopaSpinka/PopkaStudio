// vacuum.h — Vacuum: a robot vacuum's screen for the 2.06 watch held wide (502 × 410; upright too since 2 Dec 2026 —
// Pages only, VC_TALL below; the round boards 1.75C / 1.75G too since 2 Dec 2026 — Pages only, VC_ROUND; the square 4″
// ESP32-S3-Touch-LCD-4B since 3 Dec 2026 — Pages only, VC_SQ, the slider standing at the right), picked from
// web/mockups/watch206-vacuum2.html on 30 Nov 2026: look Popka (6A) — Popka the parrot rides a pixel vacuum along the
// floor, the dock at the right; look Pages (9A) — three pages sideways: the vacuum from above with its status, the mode
// (suction and water), the rooms. On both the three-way slider of 8: the knob is the robot — right Vacuum, left Mop,
// the middle Dock; it follows the finger, ticks on every mark and settles with a spring; a tap on a word goes there.
// Colors: amber vacuums, blue mops, green on the dock (charging), lavender on its way home.
// There is no vacuum yet: the status runs by itself (faster than a real one) — where its numbers come from is later.
// Black, flat fills and alpha only; what moves is small (the robot, a few dots, the knob), so a frame costs little.
// Items live in PSRAM. Included from face.h (HAS_VACUUM: the 2.06, either way; the round boards; the square ones).

#define VC_TXT 0xFFF8EE
#define VC_DIM 0x9A9A9F
#define VC_DATE 0xC9CACF
#define VC_INK 0x1B1B1F
#define VC_PILL 0x26292D
#define VC_DEEP 0x5E5F64
#define VC_TRACK 0x191B1E
#define VC_MARK 0x3A3D43
#define VC_DUST 0xE8D3B0
#define VC_RET_S 4.0f  // seconds home
enum : uint8_t { VC_DOCK, VC_VAC, VC_MOP, VC_RET };
static uint32_t VC_COL[4] = {0x6DD58C, 0xFFB547, 0x7CC4FF, 0xC6B6FF};  // (Vacuum, Mop, Dock: the Vacuum layer's colors)
static const char *const VC_TITLE[4] = {"Docked", "Vacuuming", "Mopping", "Returning"};  // (the log's too: English)
static const char *const VC_TITLE_RU[4] = {"На базе", "Уборка", "Мойка", "Возврат"};
static const char *vc_title(int st) { return TR(FL_VACUUM, VC_TITLE[st], VC_TITLE_RU[st]); }  // (on the screen)
enum : uint8_t { VC_LOOK_POPKA, VC_LOOK_PAGES };
// Font Awesome's icons (studio.py WATCH_APP_FONTS["vacuum"]: gl_vc_ic28 — the rooms, gl_vc_ic16 — the rest)
#define VC_IC_SOFA "\xEF\x92\xB8"   // couch
#define VC_IC_POT "\xEE\x94\x9A"    // kitchen-set
#define VC_IC_BED "\xEF\x88\xB6"    // bed
#define VC_IC_DOOR "\xEF\x94\xAB"   // door-open
#define VC_IC_CHECK "\xEF\x80\x8C"  // check
#define VC_IC_BOLT "\xEF\x83\xA7"   // bolt
#define VC_IC_DOWN "\xEF\x84\x87"   // angle-down
#define VC_IC_HOUSE "\xEF\x80\x95"  // house (the knob on Dock)
#define VC_IC_DROP "\xEF\x81\x83"   // droplet (the knob on Mop)

// Which way the 2.06 is held: wide (502 × 410, watch206-vacuum7.html) or upright (410 × 502, layout 4 "Big robot" of
// web/mockups/watch206-vacuum-tall.html, the user's pick 2 Dec 2026: the status at the top, the robot big in the middle
// with the floor across the whole width, area and time under it, the slider at the bottom); or the round glass (466 ×
// 466, layout 3 "Numbers at the sides" of web/mockups/round-vacuum.html, the user's pick 2 Dec 2026: the robot at the
// top with area left of it and time right of it, the status and its line under it, a straight slider shorter than the
// 2.06's — the circle is narrower down there; Mode and Rooms as the 2.06 upright's, fitted inside the circle); or the
// square 4″ (480 × 480, layout 4 "Slider at the right" of web/mockups/square-vacuum.html, the user's pick 3 Dec 2026:
// the slider stands up at the right edge — up Vacuum, the middle Dock, down Mop; the robot and the words left of it,
// the status's lines from their left edge; Mode in rows, Rooms as tiles 2 × 2 — the mockup's defaults). Only Pages'
// places differ
#if defined(HALO_WATCH_WIDE)
#define VC_TALL 0
#define VC_ROUND 0
#define VC_SQ 0
#elif defined(HALO_ROUND)
#define VC_TALL 0
#define VC_ROUND 1
#define VC_SQ 0
#elif defined(HALO_SQUARE)
#define VC_TALL 0
#define VC_ROUND 0
#define VC_SQ 1
#else
#define VC_TALL 1
#define VC_ROUND 0
#define VC_SQ 0
#endif

#define VC_VW ((float)HALO_W)
static inline void vc_finger_virtual() {}
static inline void vc_finger_real() {}
static inline const HaloView &vc_view(const HaloView &v) { return v; }
static inline float vc_pager_x(const HaloPager &p, int i) {  // a page's offset in x (Vacuum's width)
  return (i - p.off.x) * VC_VW;
}

// ---------- small helpers ----------
static uint32_t vc_seed = 7;
static inline float vc_rnd() {
  vc_seed = vc_seed * 1664525u + 1013904223u;
  return (vc_seed >> 8) * (1.0f / 16777216.0f);
}
static inline float vc_clamp(float v, float a = 0, float b = 1) {
  return v < a ? a : v > b ? b : v;
}
static inline float vc_lerp(float a, float b, float t) {
  return a + (b - a) * t;
}
static inline float vc_ease(float t) {  // ease in-out, cubic
  if (t < 0.5f) return 4 * t * t * t;
  const float u = -2 * t + 2;
  return 1 - u * u * u * 0.5f;
}
static inline float vc_snap(float v) {  // to the pixel art's grid of 3 px
  return 3.0f * (int)(v * (1.0f / 3.0f) + (v >= 0 ? 0.5f : -0.5f));
}
static uint32_t vc_mix(uint32_t a, uint32_t b, float t) {
  t = vc_clamp(t);
  const int k = (int)(t * 256);
  const int ar = a >> 16 & 255, ag = a >> 8 & 255, ab = a & 255, br = b >> 16 & 255, bg = b >> 8 & 255, bb = b & 255;
  return (uint32_t)(ar + ((br - ar) * k >> 8)) << 16 | (uint32_t)(ag + ((bg - ag) * k >> 8)) << 8 | (uint32_t)(ab + ((bb - ab) * k >> 8));
}
static float vc_wrap(float a) {  // keep an angle small (sinf of a big one is slow)
  while (a > 6.2831853f) a -= 6.2831853f;
  while (a < 0) a += 6.2831853f;
  return a;
}

// ---------- the vacuum (made up: it runs faster than a real one) ----------
struct VcSim {
  uint8_t st, prev, mode;
  uint16_t seq;
  float t, bat, area, mins, retp;
  float w[4];  // how much each status shows (they cross-fade)
};
static VcSim vs;
// The phone learns every change at once (wxble.h: a visit right away, the 'X' block of its report — 3 Dec 2026, the
// user: "I tap Mop on the watch and see the status on the phone: that is how I know the link works")
static volatile bool vc_tell;
static volatile uint32_t vc_tell_ms;  // when (millis): the beacon carries it to the room's hub first (wxble.h)
// The status is one for the house — the watch and the room's hub (the 4B) each show it and each may change it
// (4 Dec 2026, the user: "Vacuum picked on the watch — the hub shows it at once; started on the hub — the watch shows
// the real status when I open its screen; the phone sees it too"). vc_ver — the status's version: a change here adds
// one; a newer one heard over the air (the watch's beacon — beacon.h, the hub's — receiver.h) is taken with its version
static volatile uint8_t vc_ver;
static volatile int32_t vc_heard = -1;  // a newer status heard: version << 8 | status (taken in the frame task; 32 bits:
                                        // in 16 a version from 128 up was negative — "nothing heard")
static volatile uint32_t vc_opened_ms;  // the Vacuum screen opened (the watch then listens for the hub a moment)
static inline void vc_hear(uint8_t st, uint8_t ver) {  // (any task: only a note)
  if (st <= 3 && (int8_t)(ver - vc_ver) > 0) vc_heard = ver << 8 | st;
}
static void vc_sim_begin(uint8_t st) {
  vs = VcSim();
  vs.st = vs.prev = VC_DOCK, vs.mode = VC_VAC, vs.bat = 78, vs.area = 23, vs.mins = 31, vs.w[VC_DOCK] = 1;
  (void)st;
}
static void vc_go(uint8_t st) {
  if (st == vs.st) return;
  const uint8_t prev = vs.st;
  if (st == VC_VAC || st == VC_MOP) {
    vs.mode = st;
    if (prev == VC_DOCK) vs.area = 0, vs.mins = 0;
  }
  if (st == VC_RET) vs.retp = 0;
  vs.prev = prev, vs.st = st, vs.t = 0, vs.seq++;
  vc_ver = vc_ver + 1;
  vc_tell = true, vc_tell_ms = millis();
  halo_logf("vacuum: %s", VC_TITLE[st]);
}
static void vc_sim(float dt) {
  vs.t += dt;
  if (vs.st == VC_VAC || vs.st == VC_MOP) {
    vs.area += dt * (vs.st == VC_VAC ? 0.55f : 0.4f), vs.mins += dt * 0.5f;
    vs.bat = vs.bat - dt * 0.3f < 9 ? 9 : vs.bat - dt * 0.3f;
  } else if (vs.st == VC_RET) {
    vs.retp += dt * (1.0f / VC_RET_S);
    vs.bat = vs.bat - dt * 0.15f < 9 ? 9 : vs.bat - dt * 0.15f;
    if (vs.retp >= 1) vs.retp = 1, vc_go(VC_DOCK);
  } else {
    vs.bat = vs.bat + dt * 0.9f > 100 ? 100 : vs.bat + dt * 0.9f;
  }
  const float a = 1 - expf(-dt * 6);
  for (int k = 0; k < 4; k++) vs.w[k] += ((k == vs.st ? 1.0f : 0.0f) - vs.w[k]) * a;
}
static uint32_t vc_state_col() {  // the statuses' colors, mixed as they show
  float r = 0, g = 0, b = 0, n = 0;
  for (int k = 0; k < 4; k++) {
    const float w = vs.w[k];
    r += (VC_COL[k] >> 16 & 255) * w, g += (VC_COL[k] >> 8 & 255) * w, b += (VC_COL[k] & 255) * w, n += w;
  }
  if (n < 0.001f) return VC_COL[vs.st];
  const float in = 1.0f / n;
  return (uint32_t)(r * in) << 16 | (uint32_t)(g * in) << 8 | (uint32_t)(b * in);
}
static const char *vc_room(float area) {
  return area < 14 ? TR(FL_VACUUM, "Living room", "Гостиная") : area < 23 ? TR(FL_VACUUM, "Kitchen", "Кухня")
         : area < 29 ? TR(FL_VACUUM, "Hall", "Прихожая") : TR(FL_VACUUM, "Bedroom", "Спальня");
}

// ---------- the parts: the studio's FL_VPART layers on Vacuum's screen (Pages; 1 Dec 2026, the user's word) ----------
// Each element of the three pages is a layer of its own (studio.py VACUUM_PARTS, state.js VACUUM_PARTS — the same order,
// its p2): moved (dx, dy), sized from its middle (k: a text's font is made that much bigger — font, font2), its colors.
// None on the screen — each at its place, in its colors. A part's box goes to its layer's run: the editor drags it
enum : uint8_t {
  VP_ROBOT, VP_TITLE, VP_SUB, VP_STATS, VP_SLIDER, VP_WMOP, VP_WDOCK, VP_WVAC, VP_DOTS, VP_LSUCT, VP_SUCT, VP_LWATER,
  VP_WATER, VP_ROOM0, VP_BLOCK0 = VP_ROOM0 + 4, VP_INFO = VP_BLOCK0 + 3, VP_N
};
// A page's block (VP_BLOCK0 + its page): everything on that page moved and sized together, about the screen's middle
// (the user's word, 1 Dec 2026) — on top of each part's own place and size; a text's font is made at both sizes (studio.py)
// The info (VP_INFO): the status, its line, area and time moved and sized together, about the status's left edge
// The pages' order (the user's word, 1 Dec 2026: as the Weather screen's cities, his to change): which page — 0 the
// status, 1 the mode, 2 the rooms — stands in each place, left to right; the Vacuum layer's p3 (studio.py
// VACUUM_ORDERS, state.js — the same). By default the mode left, the status in the middle (it opens there), the rooms right
static const uint8_t VC_ORDERS[6][3] = {{1, 0, 2}, {0, 1, 2}, {0, 2, 1}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
static uint8_t vc_slot[3] = {1, 0, 2};  // a page's place (vc_slot[0] — where the status is)
static void vc_order_read(const FaceLayer *L) {
  const int o = L ? (int)L->p3 : 0;
  const uint8_t *ord = VC_ORDERS[o >= 0 && o < 6 ? o : 0];
  for (int i = 0; i < 3; i++) vc_slot[ord[i]] = i;
}
static const int8_t VP_PAGE[VP_N] = {0, 0, 0, 0, 0, 0, 0, 0, -1, 1, 1, 1, 1, 2, 2, 2, 2, 0, 1, 2, 0};  // (-1: on every page)
// Each part's middle — what its dx, dy move and its size is about (a word's: its place on the slider — it goes with it)
#if VC_ROUND  // (the status and its line centred on these; area and time — the stats — left and right of the robot,
              // about their middle; the rooms 2 × 2; Suction 4 and Water 3 in a row)
static const float VP_MID[VP_N][2] = {{233, 160}, {233, 272}, {233, 305}, {233, 171}, {233, 382}, {0, 0}, {0, 0}, {0, 0},
                                      {233, 440}, {66, 124}, {233, 186}, {66, 262}, {233, 324}, {150, 150},
                                      {316, 150}, {150, 310}, {316, 310}, {233, 233}, {233, 233}, {233, 233},
                                      {233, 230}};
#elif VC_SQ  // (the status's lines from their left edge; the slider's middle — its track's, standing up)
static const float VP_MID[VP_N][2] = {{176, 166}, {44, 310}, {44, 348}, {44, 392}, {412, 231}, {0, 0}, {0, 0}, {0, 0},
                                      {240, 462}, {40, 124}, {240, 192}, {40, 278}, {240, 346}, {129, 151},
                                      {351, 151}, {129, 341}, {351, 341}, {240, 240}, {240, 240}, {240, 240},
                                      {44, 350}};
#elif VC_TALL
static const float VP_MID[VP_N][2] = {{205, 226}, {205, 70}, {205, 103}, {205, 344}, {205, 412}, {0, 0}, {0, 0}, {0, 0},
                                      {205, 478}, {40, 120}, {205, 182}, {40, 262}, {205, 324}, {111.5f, 151},
                                      {298.5f, 151}, {111.5f, 331}, {298.5f, 331}, {205, 251}, {205, 251}, {205, 251},
                                      {205, 207}};
#elif defined(HAS_APPHEAD)  // (the watch held wide: under the top line — apphead.h; the mode 12 lower, the rooms from 78)
static const float VP_MID[VP_N][2] = {{118, 178}, {226, 100}, {226, 136}, {226, 184}, {251, 332}, {0, 0}, {0, 0}, {0, 0},
                                      {251, 388}, {40, 88}, {251, 150}, {40, 222}, {251, 284}, {134.5f, 143},
                                      {367.5f, 143}, {134.5f, 283}, {367.5f, 283}, {251, 205}, {251, 205}, {251, 205},
                                      {226, 142}};
#else
static const float VP_MID[VP_N][2] = {{118, 178}, {226, 100}, {226, 136}, {226, 184}, {251, 332}, {0, 0}, {0, 0}, {0, 0},
                                      {251, 388}, {40, 76}, {251, 138}, {40, 210}, {251, 272}, {134.5f, 128.5f},
                                      {367.5f, 128.5f}, {134.5f, 281.5f}, {367.5f, 281.5f}, {251, 205}, {251, 205}, {251, 205},
                                      {226, 142}};
#endif
#define VC_TALIGN (VC_TALL || VC_ROUND ? 1 : 0)  // the status's lines: centred (upright, round) or from their left edge (wide)
static const uint32_t VP_COL[VP_N][3] = {
    {0x1B1D21, 0x6B6E74, 0xD9C7A6},  // the robot: body, brushes, crumbs
    {0xFFF8EE, 0, 0}, {0x9A9A9F, 0, 0}, {0xC9CACF, 0, 0},  // the status, its line, area and time
    {0x191B1E, 0x3A3D43, 0},         // the slider: the track, its marks
    {0x7CC4FF, 0, 0}, {0xC9CACF, 0, 0}, {0xFFB547, 0, 0},  // its words
    {0xFFF8EE, 0x5E5F64, 0},         // the page dots: this page's, the others
    {0x9A9A9F, 0, 0}, {0x26292D, 0, 0}, {0x9A9A9F, 0, 0}, {0x26292D, 0, 0},  // Suction, its buttons, Water, its buttons
    {0x26292D, 0, 0}, {0x26292D, 0, 0}, {0x26292D, 0, 0}, {0x26292D, 0, 0},  // the rooms' tiles
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};  // the blocks, the info
// Where each stands by default (the user's tuning, saved as App's default 1 Dec 2026; state.js VACUUM_PARTS — the same):
// dx, dy, size — what a part gets with no layer of its own
#if VC_TALL || VC_ROUND || VC_SQ  // (upright, round, square: each at the mockup's place)
static const float VP_DEF[VP_N][3] = {{0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1},
                                      {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1},
                                      {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}};
#else
static const float VP_DEF[VP_N][3] = {{0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 2, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1},
                                      {0, -6, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1},
                                      {0, 0, 1}, {0, -24.75f, 1}, {0, 0, 1}, {0, 0, 1}, {0, 15, 1.08f}};
#endif
struct VcPart {
  float dx, dy, k;
  uint32_t c, c2, c3;
  const HaloFont *font, *font2;
  bool on;
  int8_t layer;
  float box[4];
};
static VcPart vpt[VP_N];
static FaceScreen *vc_scr;  // the screen with the Vacuum layer (face.h points here as it lays it out)
static void vc_parts_read() {
  for (int q = 0; q < VP_N; q++) {
    VcPart &p = vpt[q];
    p.dx = VP_DEF[q][0], p.dy = VP_DEF[q][1], p.k = VP_DEF[q][2], p.c = VP_COL[q][0], p.c2 = VP_COL[q][1], p.c3 = VP_COL[q][2], p.font = p.font2 = nullptr;
    p.on = true, p.layer = -1;
  }
  if (!vc_scr) return;
  for (int j = 0; j < vc_scr->n; j++) {
    const FaceLayer &Q = vc_scr->layers[j];
    if (Q.kind != FL_VPART) continue;
    const int q = (int)Q.p2;
    if (q < 0 || q >= VP_N) continue;
    VcPart &p = vpt[q];
    p.dx = Q.dx, p.dy = Q.dy, p.k = Q.k > 0.1f ? Q.k : 1, p.c = Q.color, p.c2 = Q.color2, p.c3 = Q.color3;
    p.font = Q.font, p.font2 = Q.font2, p.on = !Q.hidden && Q.p3 < 0.5f, p.layer = (int8_t)j;  // (p3 1: hidden in the project)
  }
  // the info on top of the status, its line, area and time (each keeps its own place in it)
  {
    const VcPart &I = vpt[VP_INFO];
    if (I.on && (I.dx != 0 || I.dy != 0 || I.k != 1))
      for (int q = VP_TITLE; q <= VP_STATS; q++) {
        VcPart &p = vpt[q];
        const float mx = VP_MID[q][0], my = VP_MID[q][1], ax = VP_MID[VP_INFO][0], ay = VP_MID[VP_INFO][1];
        p.dx = ax + I.dx + (mx + p.dx - ax) * I.k - mx, p.dy = ay + I.dy + (my + p.dy - ay) * I.k - my, p.k *= I.k;
      }
  }
  // each page's block on top: a part's middle goes where the block takes it, its size times the block's (a word: its
  // offset from the slider, which the block moves already, times the block's size)
  for (int q = 0; q < VP_BLOCK0; q++) {
    const int pg = VP_PAGE[q];
    if (pg < 0) continue;  // (the info: its parts carry it already)
    const VcPart &B = vpt[VP_BLOCK0 + pg];
    if (!B.on || (B.dx == 0 && B.dy == 0 && B.k == 1)) continue;
    VcPart &p = vpt[q];
    if (q >= VP_WMOP && q <= VP_WVAC) {
      p.dx *= B.k, p.dy *= B.k;
      continue;
    }
    const float mx = VP_MID[q][0], my = VP_MID[q][1], cx = VP_MID[VP_BLOCK0][0], cy = VP_MID[VP_BLOCK0][1];
    p.dx = cx + B.dx + (mx + p.dx - cx) * B.k - mx, p.dy = cy + B.dy + (my + p.dy - cy) * B.k - my, p.k *= B.k;
  }
}
static inline void vp_box(int q, const HaloItem &it) {
  VcPart &p = vpt[q];
  if (!it.shown) return;
  if (p.box[2] < p.box[0]) return (void)memcpy(p.box, it.b, sizeof(it.b));
  p.box[0] = fminf(p.box[0], it.b[0]), p.box[1] = fminf(p.box[1], it.b[1]);
  p.box[2] = fmaxf(p.box[2], it.b[2]), p.box[3] = fmaxf(p.box[3], it.b[3]);
}
// Where a part's thing goes: from (x, y) about the part's middle (mx, my), scaled by k, moved by dx, dy
static inline float vp_x(int q, float x, float mx) {
  return mx + vpt[q].dx + (x - mx) * vpt[q].k;
}
static inline float vp_y(int q, float y, float my) {
  return my + vpt[q].dy + (y - my) * vpt[q].k;
}
static inline const HaloFont *vp_font(int q, const HaloFont *f) {
  return vpt[q].font ? vpt[q].font : f;
}

// ---------- items in PSRAM ----------
static HaloItem *vc_items(int n) {
  void *p = nullptr;
#ifndef __EMSCRIPTEN__
  p = heap_caps_calloc(n, sizeof(HaloItem), MALLOC_CAP_SPIRAM);
#endif
  if (!p) p = calloc(n, sizeof(HaloItem));
  HaloItem *it = (HaloItem *)p;
  for (int k = 0; k < n; k++) new (it + k) HaloItem();
  return it;
}
static HaloSpringK K_VC_SNAP, K_VC_POP, K_VC_SHOW;

// ---------- the three-way slider of 8: Mop · Dock · Vacuum ----------
// The knob shows the mode where it stands (web/mockups/watch206-vacuum7.html, 1 Dec 2026): a spiral — Vacuum, a drop —
// Mop, a house — Dock. It follows the finger (held from the knob), ticks — grows for a moment — on every mark it
// crosses, and when let go settles on the nearest mark (with the finger's speed thrown in): right starts vacuuming,
// left mopping, the middle sends it home. A tap on the track goes to the mark nearest the tap
struct VcSlCfg {
  float cross, th, a0, a1, det[3], kr;  // the middle line, thickness, ends; the marks: Mop, Dock, Vacuum; the knob
  float lab[3];                          // where each word stands (Vacuum's: its gap to the right end = Mop's to the left)
  // Standing up (the square's): the track along y, the marks counted upward — a place along it is mir − y (so Vacuum,
  // the biggest, is at the top), cross — its middle's x; mir — a0 + a1 of the slider as made (its part moves it after)
  uint8_t vert;
  float mir;
};
enum : uint8_t { VC_D_MOP, VC_D_DOCK, VC_D_VAC };
#define VC_DUSTN 14
enum {
  VC_SI_TRACK, VC_SI_FILL, VC_SI_DOT0, VC_SI_LAB0 = VC_SI_DOT0 + 3, VC_SI_DUST0 = VC_SI_LAB0 + 3,
  VC_SI_PULSE = VC_SI_DUST0 + VC_DUSTN, VC_SI_RET, VC_SI_KNOB, VC_SI_ICON, VC_SI_SP0, VC_SI_N = VC_SI_SP0 + 10
};
struct VcSlider {
  const VcSlCfg *c;
  HaloSpring x, sc;
  bool held, tap;
  float off, tapa, la;
  int8_t det;
  struct { bool on; float a, cr, v; } dust[VC_DUSTN];
  HaloItem *it;
};
static const char *const VC_LAB[3] = {"Mop", "Dock", "Vacuum"};
static const char *const VC_LAB_RU[3] = {"Мыть", "База", "Убрать"};
static const uint32_t VC_LABC[3] = {0x7CC4FF, VC_DATE, 0xFFB547};
static VcSlCfg vc_cfg_live;  // (Pages: the slider as its part has it — moved and sized; its words — their parts)
extern const HaloFont gl_vc_t18, gl_vc_ic30;
static inline int vc_det_of(uint8_t st) {
  return st == VC_VAC ? VC_D_VAC : st == VC_MOP ? VC_D_MOP : VC_D_DOCK;
}
static int vc_det(const VcSlCfg *c, float a) {
  int best = VC_D_DOCK;
  float bd = 1e9f;
  for (int k = 0; k < 3; k++) {
    const float d = fabsf(a - c->det[k]);
    if (d < bd) bd = d, best = k;
  }
  return best;
}
static void vc_commit(int d) {
  if (d == VC_D_VAC && vs.st != VC_VAC) vc_go(VC_VAC);
  else if (d == VC_D_MOP && vs.st != VC_MOP) vc_go(VC_MOP);
  else if (d == VC_D_DOCK && (vs.st == VC_VAC || vs.st == VC_MOP)) vc_go(VC_RET);
}
static void vc_slider_begin(VcSlider &s, const VcSlCfg *c) {
  HaloItem *it = s.it ? s.it : vc_items(VC_SI_N);
  memset((void *)&s, 0, sizeof(s));
  s.it = it, s.c = c;
  halo_spring_set(s.x, c->det[vc_det_of(vs.st)]);
  halo_spring_set(s.sc, 1);
  s.det = vc_det(c, s.x.x);
}
static inline float vc_rub(float u) {  // past an end: the farther, the less it gives
  return 60 * 0.32f * u / (1 + 0.9f * u);
}
// ox — where the slider's page is (the pages look); enabled — the finger may take it
static void vc_slider_update(VcSlider &s, float dt, float ox, bool enabled) {
  const VcSlCfg *c = s.c;
  const HaloFinger &f = halo_finger;
  const bool V = c->vert;
  if (f.pressed && enabled && !f.owner && (V || f.x > 26)) {
    const float a = V ? c->mir - f.y : f.x - ox, cr = V ? f.x - ox - c->cross : f.y - c->cross;
    if (fabsf(cr) <= c->th * 0.5f + 10 && a >= c->a0 - 10 && a <= c->a1 + 10 && halo_finger_claim(&s)) {
      if (fabsf(a - s.x.x) < c->kr + 18) s.held = true, s.off = a - s.x.x, s.sc.target = 1.1f;
      else s.tap = true, s.tapa = a;
    }
  }
  if (s.held) {
    if (f.down) {
      float v = (V ? c->mir - f.y : f.x - ox) - s.off;
      const float lo = c->det[0], hi = c->det[2];
      if (v < lo) v = lo - vc_rub((lo - v) * (1.0f / 60));
      if (v > hi) v = hi + vc_rub((v - hi) * (1.0f / 60));
      s.x.x = s.x.target = v, s.x.v = 0;
    } else {
      s.held = false, s.sc.target = 1;
      vc_commit(vc_det(c, s.x.x + (V ? -f.vy : f.vx) * 0.12f));
    }
  } else if (s.tap && !f.down) {
    s.tap = false, s.sc.v += 4;
    vc_commit(vc_det(c, s.tapa));
  }
  if (!s.held) {
    s.x.target = c->det[vc_det_of(vs.st)];
    halo_spring_run(s.x, K_VC_SNAP, dt);
  }
  halo_spring_run(s.sc, K_VC_POP, dt);
  const int d = vc_det(c, s.x.x);
  if (d != s.det) {
    s.det = d;
    if (s.held) s.sc.v += 5;  // a tick on every mark
  }
  // (Pages: nothing flies along the track any more — round 6; Popka keeps its dust into the knob)
  const float a = s.x.x;
  for (auto &p : s.dust) {
    if (!p.on) {
      if (s.c->lab[0] < 0 && vs.w[VC_VAC] > 0.5f && vc_rnd() < dt * 9)
        p.on = true, p.a = a - (c->kr + 30 + vc_rnd() * 240), p.cr = (vc_rnd() - 0.5f) * c->th * 0.5f, p.v = 30 + vc_rnd() * 40;
      continue;
    }
    p.v += 260 * dt, p.a += p.v * dt, p.cr *= 1 - dt * 3;
    if (a - p.a - c->kr + 4 < 0) p.on = false;
  }
}
static void vc_slider_layout(VcSlider &s, const HaloView &v, float ox, float t) {
  const VcSlCfg *c = s.c;
  HaloItem *it = s.it;
  const float h = c->th * 0.5f, a = s.x.x, dk = c->det[VC_D_DOCK], cy = c->cross, da = a - dk;
  const uint32_t side = VC_COL[da > 0 ? VC_VAC : VC_MOP];
  // a place along the track (al) and across it (co) on the screen: lying — x along, y across; standing — y along (up)
  const bool V = c->vert;
  auto PX = [&](float al, float co) { return V ? c->cross + co + ox : al + ox; };
  auto PY = [&](float al, float co) { return V ? c->mir - al : cy + co; };
  const uint32_t kc = vc_mix(VC_TXT, side, fabsf(da) * (1.0f / (c->det[VC_D_VAC] - dk)));
  const float wd = vs.w[VC_DOCK];
  HaloItem &tr = it[VC_SI_TRACK];
  tr.kind = HI_RRECT, tr.x = PX((c->a0 + c->a1) * 0.5f, 0), tr.y = PY((c->a0 + c->a1) * 0.5f, 0), tr.r = h;
  tr.w = V ? c->th : c->a1 - c->a0, tr.h = V ? c->a1 - c->a0 : c->th;
  const bool live = c == &vc_cfg_live, son = !live || vpt[VP_SLIDER].on;
  tr.color = live ? vpt[VP_SLIDER].c : VC_TRACK, tr.alpha = son ? 1 : 0, tr.scale = 1, tr.on_black = true;
  halo_view_commit(tr, v);
  HaloItem &fi = it[VC_SI_FILL];
  const float x0 = (da < 0 ? a : dk) - (h - 8), x1 = (da < 0 ? dk : a) + (h - 8);
  const float in8 = 8 * c->th * (1.0f / 84);
  fi.kind = HI_RRECT, fi.x = PX((x0 + x1) * 0.5f, 0), fi.y = PY((x0 + x1) * 0.5f, 0), fi.r = h - in8;
  fi.w = V ? c->th - 2 * in8 : x1 - x0, fi.h = V ? x1 - x0 : c->th - 2 * in8;
  fi.color = side, fi.alpha = son && fabsf(da) > 2 ? 0.26f : 0, fi.scale = 1;
  halo_view_commit(fi, v);
  for (int k = 0; k < 3; k++) {
    HaloItem &d = it[VC_SI_DOT0 + k];
    d.kind = HI_CIRCLE, d.x = PX(c->det[k], 0), d.y = PY(c->det[k], 0), d.r = 3, d.color = live ? vpt[VP_SLIDER].c2 : VC_MARK;
    d.alpha = son ? 1 : 0, d.scale = 1;
    halo_view_commit(d, v);
    HaloItem &l = it[VC_SI_LAB0 + k];
    const int wq = VP_WMOP + k;  // (its word's part)
    l.kind = HI_TEXT, l.font = live ? vp_font(wq, &gl_vc_t18) : &gl_vc_t18, l.text = TR(FL_VACUUM, VC_LAB[k], VC_LAB_RU[k]), l.align = 1;
    const float la = c->lab[0] < 0 ? c->det[k] : c->lab[k];
    l.x = PX(la, 0) + (live ? vpt[wq].dx : 0), l.y = PY(la, 0) + (live ? vpt[wq].dy : 0);
    l.color = live ? vpt[wq].c : VC_LABC[k], l.scale = 1;
    l.alpha = (!live || vpt[wq].on ? 1 : 0) * vc_clamp((fabsf(a - c->det[k]) - c->kr * 0.8f) * (1.0f / 60));
    halo_view_commit(l, v);
  }
  for (int k = 0; k < VC_DUSTN; k++) {
    const auto &p = s.dust[k];
    HaloItem &d = it[VC_SI_DUST0 + k];
    const float gap = a - p.a - c->kr + 4;
    d.kind = HI_CIRCLE, d.x = PX(p.a, p.cr), d.y = PY(p.a, p.cr), d.r = 2.2f, d.color = VC_DUST, d.scale = 1;
    d.alpha = p.on && p.a > c->a0 + 8 ? vc_clamp(gap * (1.0f / 30)) : 0, d.on_black = false;
    halo_view_commit(d, v);
  }
  {
    float ph = t * 0.7f;
    ph -= (int)ph;
    HaloItem &r = it[VC_SI_PULSE];
    r.kind = HI_RING, r.x = PX(a, 0), r.y = PY(a, 0), r.r = c->kr + 3 + ph * 16, r.w = 2.4f, r.v = 1, r.color = VC_COL[VC_DOCK];
    r.color2 = 0, r.alpha = son ? wd * 0.6f * (1 - ph) : 0, r.scale = 1;
    halo_view_commit(r, v);
    HaloItem &q = it[VC_SI_RET];
    q.kind = HI_RING, q.x = PX(a, 0), q.y = PY(a, 0), q.r = c->kr + 7, q.w = 4, q.v = vs.retp < 0.001f ? 0.001f : vs.retp;
    q.color = VC_COL[VC_RET], q.color2 = 0x2A2C30, q.alpha = son ? vs.w[VC_RET] : 0, q.scale = 1;
    halo_view_commit(q, v);
  }
  const float sc = s.sc.x, f = c->kr * (1.0f / 38) * sc, kx = PX(a, 0), ky = PY(a, 0);
  HaloItem &kn = it[VC_SI_KNOB];
  kn.kind = HI_CIRCLE, kn.x = kx, kn.y = ky, kn.r = c->kr * sc, kn.color = kc, kn.alpha = son ? 1 : 0, kn.scale = 1;
  halo_view_commit(kn, v);
  // the mode where the knob stands: a spiral (Vacuum: ten arcs, each a little nearer the middle), a drop (Mop), a house
  const float u = da * (1.0f / (c->det[VC_D_VAC] - dk));
  const int mode = u > 0.5f ? 2 : u < -0.5f ? 0 : 1;
  HaloItem &ic = it[VC_SI_ICON];
  ic.kind = HI_TEXT, ic.font = &gl_vc_ic30, ic.text = mode == 0 ? VC_IC_DROP : VC_IC_HOUSE, ic.align = 1, ic.x = kx, ic.y = ky;
  ic.color = VC_INK, ic.alpha = mode == 2 || !son ? 0 : 1, ic.scale = c->kr * sc * (1.0f / 35), ic.on = nullptr;
  halo_view_commit(ic, v);
  for (int q = 0; q < 10; q++) {
    HaloItem &sp = it[VC_SI_SP0 + q];
    const float span = 1.0681415f;  // (3.4 π over 10)
    sp.kind = HI_ARC, sp.x = kx, sp.y = ky, sp.r = (17 - 14 * (q + 0.5f) * 0.1f) * f, sp.w = 2 * f;
    sp.a0 = q * span - 0.04f, sp.a1 = (q + 1) * span + 0.04f, sp.color = VC_INK, sp.alpha = mode == 2 && son ? 1 : 0, sp.scale = 1;
    halo_view_commit(sp, v);
  }
}
static void vc_slider_draw(const VcSlider &s) {
  for (int k = 0; k < VC_SI_N; k++) halo_item_draw(s.it[k]);
}

// ---------- look Popka (6A): Popka rides a pixel vacuum along the floor ----------
// Cells of 3 px (vacuum_px.h, made by assets/make_vacuum.py). Vacuuming — it goes to and fro and eats the dust on the
// floor, puffs fly behind it, Popka flaps; mopping — a pad under it, the floor behind it wet (it dries in ~8 s) and
// glints; home — it drives into the dock; on the dock — the bolt blinks, Popka sleeps ("z")
#include "vacuum_px.h"
#define VC_FL 280.0f  // the floor
#define VC_XL 36.0f   // the robot's left edge sweeps from here …
#define VC_XR 240.0f  // … to here
#define VC_DX 410.0f  // the dock's left edge
#define VC_XD (VC_DX - 52 * 3)  // the robot's left edge on the dock
#define VC_NWET 137             // floor cells up to the dock
#define VC_NRUN 12              // items for the wet floor's runs
#define VC_NSPECK 16
#define VC_NPUFF 12
#define VC_NSPARK 5
enum {
  VC_PI_FLOOR, VC_PI_RUN0, VC_PI_DOCK = VC_PI_RUN0 + VC_NRUN, VC_PI_SPECK0, VC_PI_SPARK0 = VC_PI_SPECK0 + VC_NSPECK,
  VC_PI_PUFF0 = VC_PI_SPARK0 + 2 * VC_NSPARK, VC_PI_PAD = VC_PI_PUFF0 + VC_NPUFF, VC_PI_ROBOT, VC_PI_LED, VC_PI_POPKA,
  VC_PI_Z0, VC_PI_N = VC_PI_Z0 + 2
};
struct VcScene {
  float x, ph, x0, ft, wd, pf, sk;
  int8_t dir;
  uint8_t fr, hub;
  uint16_t seq;
  float wet[VC_NWET];  // when each floor cell got wet (the scene's own clock), -99 — dry
  float now;
  struct { float x, a, rt; } speck[VC_NSPECK];
  struct { bool on; float x, y, vx, vy, l; uint8_t s; } puff[VC_NPUFF];
  struct { bool on; float x, y, l; } spark[VC_NSPARK];
  HaloItem *it;
};
static VcScene vp;
static inline float vc_speck_x() {
  return VC_XL + 3 * (int)(vc_rnd() * ((VC_DX - 24 - VC_XL) * (1.0f / 3)));
}
static void vc_scene_begin() {
  HaloItem *it = vp.it ? vp.it : vc_items(VC_PI_N);
  memset((void *)&vp, 0, sizeof(vp));
  vp.it = it, vp.x = vp.x0 = VC_XD, vp.dir = -1, vp.seq = 0xFFFF;
  for (auto &w : vp.wet) w = -99;
  for (auto &p : vp.speck) p.x = vc_speck_x(), p.a = 1;
}
static void vc_scene_update(float dt) {
  VcScene &z = vp;
  z.now += dt;
  const bool work = vs.st == VC_VAC || vs.st == VC_MOP;
  if (z.seq != vs.seq) {
    z.seq = vs.seq;
    if (work) z.ph = 6.2831853f - acosf(vc_clamp(1 - 2 * vc_clamp((z.x - VC_XL) * (1.0f / (VC_XR - VC_XL))), -1, 1));
    if (vs.st == VC_RET) z.x0 = z.x;
  }
  float nx = z.x;
  if (work) {
    z.ph += dt * 0.85f * 210 * (1.0f / (VC_XR - VC_XL));
    if (z.ph > 12.566371f) z.ph -= 6.2831853f;
    nx = VC_XL + (VC_XR - VC_XL) * (1 - cosf(z.ph)) * 0.5f;
  } else if (vs.st == VC_RET) {
    nx = vc_lerp(z.x0, VC_XD, vc_ease(vc_clamp(vs.retp * (1.0f / 0.95f))));
  } else {
    nx = z.x + (VC_XD - z.x) * (dt * 6 > 1 ? 1 : dt * 6);
  }
  const float dx = nx - z.x;
  if (fabsf(dx) > 0.05f) z.dir = dx > 0 ? 1 : -1;
  z.x = nx, z.wd += fabsf(dx);
  if (z.wd > 9) z.wd = 0, z.hub ^= 1;
  // Popka flaps while it works, sleeps on the dock
  const float per = vs.st == VC_VAC ? 0.08f : vs.st == VC_MOP ? 0.12f : vs.st == VC_RET ? 0.06f : 0;
  if (per > 0) {
    z.ft += dt;
    while (z.ft > per) z.ft -= per, z.fr = (z.fr + 1) & 7;
  } else z.fr = 0;
  // the floor behind it gets wet while it mops
  if (vs.st == VC_MOP) {
    const float bx = z.x + 78;
    for (int i = (int)((bx - 70) * (1.0f / 3)); i <= (int)((bx + 70) * (1.0f / 3)); i++)
      if (i >= 0 && i < VC_NWET) z.wet[i] = z.now;
  }
  if (vs.w[VC_MOP] > 0.5f && vc_rnd() < dt * 6) {
    const int i = (int)(vc_rnd() * VC_NWET);
    if (z.now - z.wet[i] < 5)
      for (auto &p : z.spark)
        if (!p.on) {
          p.on = true, p.x = i * 3, p.y = VC_FL - 9, p.l = 0;
          break;
        }
  }
  for (auto &p : z.spark)
    if (p.on && (p.l += dt) >= 0.6f) p.on = false;
  // dust on the floor: eaten as the vacuum passes over it, back after a while somewhere else
  for (auto &p : z.speck) {
    if (p.a <= 0) {
      p.rt -= dt;
      if (p.rt <= 0 && fabsf(p.x - (z.x + 78)) > 110) p.a = 1;
      continue;
    }
    if (vs.st == VC_VAC && p.x > z.x && p.x < z.x + 156) p.a = 0, p.rt = 3 + vc_rnd() * 4, p.x = vc_speck_x();
  }
  if (vs.w[VC_VAC] > 0.5f) {
    z.pf += dt;
    while (z.pf > 0.12f) {
      z.pf -= 0.12f;
      for (auto &p : z.puff)
        if (!p.on) {
          p.on = true, p.x = z.dir > 0 ? z.x - 6 : z.x + 156 + 3, p.y = VC_FL - 18, p.vx = -z.dir * (20 + vc_rnd() * 25);
          p.vy = -18 - vc_rnd() * 22, p.l = 0, p.s = vc_rnd() < 0.5f ? 2 : 1;
          break;
        }
    }
  }
  for (auto &p : z.puff)
    if (p.on) {
      p.x += p.vx * dt, p.y += p.vy * dt;
      if ((p.l += dt) >= 1) p.on = false;
    }
}
static void vc_px(HaloItem &it, const HaloPixels *px, int frame, float x, float y, float alpha, const HaloView &v) {
  it.kind = HI_PIXELS, it.pixels = px, it.frame = frame, it.x = x, it.y = y, it.scale = 3, it.alpha = alpha, it.a0 = 0;
  halo_view_commit(it, v);
}
static void vc_sq(HaloItem &it, float x0, float y0, float w, float h, uint32_t col, float alpha, const HaloView &v) {
  it.kind = HI_RRECT, it.x = x0 + w * 0.5f, it.y = y0 + h * 0.5f, it.w = w, it.h = h, it.r = 0, it.color = col;
  it.alpha = alpha, it.scale = 1, it.on_black = false;
  halo_view_commit(it, v);
}
static void vc_scene_layout(const HaloView &v, float t, uint32_t col) {
  VcScene &z = vp;
  HaloItem *it = z.it;
  const float wd = vs.w[VC_DOCK], wm = vs.w[VC_MOP];
  vc_sq(it[VC_PI_FLOOR], 0, VC_FL, VC_VW, 3, 0x2A2C30, 1, v);
  // the wet floor: runs of cells of one wetness — a few items instead of a cell each
  int run = 0, i = 0;
  while (i < VC_NWET && run < VC_NRUN) {
    const float age = z.now - z.wet[i];
    const int lv = age < 5 ? 6 : age < 8 ? (int)((1 - (age - 5) * (1.0f / 3)) * 6 + 0.5f) : 0;
    int j = i + 1;
    while (j < VC_NWET) {
      const float ag = z.now - z.wet[j];
      const int l2 = ag < 5 ? 6 : ag < 8 ? (int)((1 - (ag - 5) * (1.0f / 3)) * 6 + 0.5f) : 0;
      if (l2 != lv) break;
      j++;
    }
    if (lv > 0) vc_sq(it[VC_PI_RUN0 + run++], i * 3, VC_FL + 3, (j - i) * 3, 6, VC_COL[VC_MOP], lv * (0.6f / 6), v);
    i = j;
  }
  for (; run < VC_NRUN; run++) it[VC_PI_RUN0 + run].alpha = 0, halo_view_commit(it[VC_PI_RUN0 + run], v);
  const bool on = wd > 0.5f && sinf(vc_wrap(t * 4)) > -0.2f;
  vc_px(it[VC_PI_DOCK], &vc_dock, on ? 1 : 0, VC_DX, VC_FL, 1, v);
  for (int k = 0; k < VC_NSPECK; k++)
    vc_sq(it[VC_PI_SPECK0 + k], z.speck[k].x, VC_FL - 3, 3, 3, 0x6B6D72, z.speck[k].a > 0 ? 1 : 0, v);
  for (int k = 0; k < VC_NSPARK; k++) {
    const auto &p = z.spark[k];
    const bool big = p.on && p.l > 0.15f && p.l < 0.45f;
    vc_sq(it[VC_PI_SPARK0 + 2 * k], big ? p.x - 3 : p.x, p.y, big ? 9 : 3, 3, 0xFFF3C4, p.on ? 1 : 0, v);
    vc_sq(it[VC_PI_SPARK0 + 2 * k + 1], p.x, p.y - 3, 3, 9, 0xFFF3C4, big ? 1 : 0, v);
  }
  for (int k = 0; k < VC_NPUFF; k++) {
    const auto &p = z.puff[k];
    vc_sq(it[VC_PI_PUFF0 + k], vc_snap(p.x), vc_snap(p.y), 3 * p.s, 3 * p.s, p.l < 0.5f ? VC_DIM : VC_DEEP, p.on ? 1 - p.l : 0, v);
  }
  const float rx = vc_snap(z.x), ry = VC_FL - 36, mid = rx + 78;
  vc_sq(it[VC_PI_PAD], rx + 12, VC_FL - 3, 132, 3, VC_COL[VC_MOP], wm, v);
  vc_px(it[VC_PI_ROBOT], &vc_robot, (z.dir > 0 ? 0 : 2) + z.hub, mid, VC_FL, 1, v);
  vc_sq(it[VC_PI_LED], rx + (z.dir > 0 ? 46 : 4) * 3, ry + 15, 6, 6, col, 1, v);
  const float pxc = vc_snap(mid + (24 - VC_POPKA_CX) * 3 * z.dir);
  vc_px(it[VC_PI_POPKA], &vc_popka, z.fr + (z.dir > 0 ? 0 : 8), pxc, ry + 3, 1, v);
  const float top = ry + 3 - 33 * 3;  // Popka's image's top
  for (int k = 0; k < 2; k++) {
    float p = t * 0.4f + k * 0.5f;
    p -= (int)p;
    vc_px(it[VC_PI_Z0 + k], &vc_z, 0, vc_snap(mid + 36 + p * 30) + 6, vc_snap(top + 24 - p * 40) + 6,
          wd > 0.3f ? wd * sinf(p * 3.1415927f) : 0, v);
  }
}
static void vc_scene_draw() {
  for (int k = 0; k < VC_PI_N; k++) halo_item_draw(vp.it[k]);
}

// ---------- look Pages (9A): three pages sideways ----------
// 1 — the vacuum from above, its status and the slider; 2 — the mode: suction and water; 3 — the rooms to clean: a tile
// fills with the mode's color as it is cleaned and gets a check mark. Dots at the bottom: where you are.
// The vacuum from above (web/mockups/watch206-vacuum7.html, approved 1 Dec 2026): it stands, the floor runs back under
// it. Crumbs lie on the floor; those in front of it, as wide as it cleans, are sucked in (they fly to its front), those
// beside it ride past — behind it a clean lane stays with crumbs along its edges. Mopping lays a wet strip with glints
// from under it; stopped, the strip rides away with the floor. Its side brushes turn so each sweeps toward the middle in
// front; the lidar stands still; no rings, no charge ring; arrows down on its way home. All in "floor coordinates": a
// thing at u is drawn at y = cy + (f − u). Flat fills only: a few dozen small circles and rectangles a frame
extern const HaloFont gl_vc_t20, gl_vc_ic28, gl_vc_ic16;
static const char *const VC_SUCT[4] = {"Quiet", "Normal", "Turbo", "Max"};
static const char *const VC_WATER[3] = {"Low", "Medium", "High"};
static const char *const VC_WATER_LC[3] = {"low", "medium", "high"};
static const char *const VC_SUCT_RU[4] = {"Тихо", "Норма", "Турбо", "Макс"};
static const char *const VC_WATER_RU[3] = {"Мало", "Средне", "Много"};
static const char *const VC_WATER_LC_RU[3] = {"мало", "средне", "много"};
static const char *vc_suct(int k) { return TR(FL_VACUUM, VC_SUCT[k], VC_SUCT_RU[k]); }
static const char *vc_water(int k) { return TR(FL_VACUUM, VC_WATER[k], VC_WATER_RU[k]); }
struct VcRoom {
  const char *name, *icon;
  int area;
};
static const VcRoom VC_ROOMS[4] = {{"Living room", VC_IC_SOFA, 18}, {"Kitchen", VC_IC_POT, 9}, {"Bedroom", VC_IC_BED, 12}, {"Hall", VC_IC_DOOR, 6}};
static const char *const VC_ROOM_RU[4] = {"Гостиная", "Кухня", "Спальня", "Прихожая"};
static const char *vc_room_name(int i) { return TR(FL_VACUUM, VC_ROOMS[i].name, VC_ROOM_RU[i]); }
#define VC_NCR 44     // crumbs (on the floor and in the air)
#define VC_NWSEG 3    // wet strips (the one being laid, the ones riding away)
#define VC_NWBAND 7   // bands of a strip (each flat; they fade toward the slider)
#define VC_NGL 12     // glints on the wet floor
enum {
  VC_KI_WET0, VC_KI_GL0 = VC_KI_WET0 + VC_NWSEG * VC_NWBAND * 3, VC_KI_CR0 = VC_KI_GL0 + VC_NGL,
  VC_KI_BR0 = VC_KI_CR0 + VC_NCR, VC_KI_BODY = VC_KI_BR0 + 12, VC_KI_RIM, VC_KI_BUMP, VC_KI_LED, VC_KI_TUR, VC_KI_TURIN,
  VC_KI_BOLT, VC_KI_CHEV0, VC_KI_N = VC_KI_CHEV0 + 3
};
enum { VC_SG_A, VC_SG_B, VC_SG_T, VC_SG_N };  // a segment: its body, its round end, its word
enum { VC_TL_EDGE, VC_TL_BODY, VC_TL_FILL, VC_TL_ICON, VC_TL_NAME, VC_TL_AREA, VC_TL_CHK, VC_TL_CHKI, VC_TL_N };
enum {
  VC_GI_SUCT, VC_GI_WATER, VC_GI_SEG0, VC_GI_TILE0 = VC_GI_SEG0 + 7 * VC_SG_N, VC_GI_DOT0 = VC_GI_TILE0 + 4 * VC_TL_N,
  VC_GI_N = VC_GI_DOT0 + 3
};
struct VcPages {
  HaloPager pg;
  uint8_t suction, water;
  bool room[4];
  float ba, f;  // the brushes' turn; how far it has driven (the floor's u under its middle)
  HaloSpring kick;
  uint16_t seq;
  struct { bool on, fly; float u, x, r, dx, dy, sp; uint32_t c; } cr[VC_NCR];  // a crumb: on the floor (u, x) or flying (dx, dy)
  float crlast;
  bool crinit;
  struct { bool on, live; float u0, u1; } wet[VC_NWSEG];
  struct { bool on; float u, x, h; } gl[VC_NGL];
  HaloSpring seg[7], segp[7], chk[4];  // a segment's color (0 → 1 chosen), its press; a tile's check mark
  HaloItem *ki, *gi;
};
static VcPages vg;
static void vc_pages_begin() {
  HaloItem *ki = vg.ki ? vg.ki : vc_items(VC_KI_N), *gi = vg.gi ? vg.gi : vc_items(VC_GI_N);
  memset((void *)&vg, 0, sizeof(vg));
  vg.ki = ki, vg.gi = gi, vg.suction = 2, vg.water = 1, vg.room[0] = vg.room[1] = true, vg.seq = 0xFFFF;
  halo_pager_begin(vg.pg, 3);
  for (int k = 0; k < 7; k++) halo_spring_set(vg.seg[k], (k < 4 ? k == vg.suction : k - 4 == vg.water) ? 1 : 0), halo_spring_set(vg.segp[k], 1);
  halo_spring_set(vg.kick, 0);
}
// The rooms to clean (the chosen ones, or all when none is), how far each is, which one it is in now
static int vc_queue(int *q) {
  int n = 0;
  for (int i = 0; i < 4; i++)
    if (vg.room[i]) q[n++] = i;
  if (!n)
    for (int i = 0; i < 4; i++) q[n++] = i;
  return n;
}
static int vc_progress(float *p) {
  int q[4];
  const int n = vc_queue(q);
  float acc = 0;
  int cur = -1;
  for (int i = 0; i < 4; i++) p[i] = 0;
  for (int k = 0; k < n; k++) {
    const int i = q[k];
    p[i] = vc_clamp((vs.area - acc) * (1.0f / VC_ROOMS[i].area));
    if (cur < 0 && p[i] < 1) cur = i;
    acc += VC_ROOMS[i].area;
  }
  return cur < 0 ? q[n - 1] : cur;
}
static bool vc_in(float x, float y, float x0, float y0, float w, float h) {
  return x >= x0 && x <= x0 + w && y >= y0 && y <= y0 + h;
}
// A button of Suction (0..3) or Water (4..6), a room's tile — where its part has it (on its page at rest)
struct VcRect {
  float x, y, w, h, k;
};
static VcRect vc_seg(int k) {
  const int q = k < 4 ? VP_SUCT : VP_WATER;
#if VC_ROUND
  const float x = k < 4 ? 49 + k * 92 : 49 + (k - 4) * 122.67f, y = k < 4 ? 142 : 280, w = k < 4 ? 86 : 116.67f;
#elif VC_SQ  // (96 high: the square has room)
  const float x = k < 4 ? 24 + k * 109.5f : 24 + (k - 4) * 146, y = k < 4 ? 144 : 298, w = k < 4 ? 103.5f : 140;
#elif VC_TALL
  const float x = k < 4 ? 24 + k * 92 : 24 + (k - 4) * 122.67f, y = k < 4 ? 138 : 280, w = k < 4 ? 86 : 116.67f;
#else
  const float x = k < 4 ? 24 + k * 115 : 24 + (k - 4) * 153, y = k < 4 ? 94 : 228, w = k < 4 ? 109 : 148;
#endif
  const float h = VC_SQ ? 96 : 88;
  return {vp_x(q, x, VP_MID[q][0]), vp_y(q, y, VP_MID[q][1]), w * vpt[q].k, h * vpt[q].k, vpt[q].k};
}
static VcRect vc_tile(int i) {
  const int q = VP_ROOM0 + i;
#if VC_ROUND
  const float x = 70 + (i & 1) * 166, y = 74 + (i >> 1) * 160, w = 160, h = 152;
#elif VC_SQ
  const float x = 24 + (i & 1) * 222, y = 62 + (i >> 1) * 190, w = 210, h = 178;
#elif VC_TALL
  const float x = 24 + (i & 1) * 187, y = 66 + (i >> 1) * 180, w = 175, h = 170;
#elif defined(HAS_APPHEAD)  // (under the top line: from 78, 130 high)
  const float x = 24 + (i & 1) * 233, y = 78 + (i >> 1) * 140, w = 221, h = 130;
#else
  const float x = 24 + (i & 1) * 233, y = 58 + (i >> 1) * 153, w = 221, h = 141;
#endif
  return {vp_x(q, x, x + w * 0.5f), vp_y(q, y, y + h * 0.5f), w * vpt[q].k, h * vpt[q].k, vpt[q].k};
}
// ---------- the floor under the vacuum from above (page 1) ----------
// the robot's radius and its middle on page 1 (its part's: 60 at 118, 178 — moved, sized); the floor's lane from its
// middle (left of the words) and from its top to above the slider
#if VC_ROUND  // (round: 56 big, the floor a narrow lane between area and time, from under the clock to above the status)
#define VC_R0 56.0f
#define VC_LANE0 -83.0f
#define VC_LANE1 83.0f
#define VC_FL_UP 100.0f
#define VC_FL_DN 92.0f
#elif VC_SQ  // (square: 70 big, the floor a lane left of the slider, from under the clock to above the status)
#define VC_R0 70.0f
#define VC_LANE0 -120.0f
#define VC_LANE1 124.0f
#define VC_FL_UP 126.0f
#define VC_FL_DN 114.0f
#elif VC_TALL  // (upright: 80 big, the floor across the whole width, from under the status to above area and time)
#define VC_R0 80.0f
#define VC_LANE0 -205.0f
#define VC_LANE1 205.0f
#define VC_FL_UP 106.0f
#define VC_FL_DN 118.0f
#else
#define VC_R0 60.0f
#define VC_LANE0 -112.0f
#define VC_LANE1 98.0f
#define VC_FL_UP 122.0f
#define VC_FL_DN 122.0f
#endif
static float VC_R = VC_R0, VC_PCX = VP_MID[VP_ROBOT][0], VC_PCY = VP_MID[VP_ROBOT][1], VC_FL_TOP = 56, VC_FL_BOT = 300;
static void vc_robot_place() {
  VC_R = VC_R0 * vpt[VP_ROBOT].k, VC_PCX = VP_MID[VP_ROBOT][0] + vpt[VP_ROBOT].dx, VC_PCY = VP_MID[VP_ROBOT][1] + vpt[VP_ROBOT].dy;
  VC_FL_TOP = VC_PCY - VC_FL_UP, VC_FL_BOT = VC_PCY + VC_FL_DN;
}
static inline float vc_ys(float u) {
  return VC_PCY + (vg.f - u);
}
static inline float vc_us(float y) {
  return vg.f + VC_PCY - y;
}
static void vc_crumb(float u) {
  for (auto &c : vg.cr)
    if (!c.on) {
      c.on = true, c.fly = false, c.u = u, c.x = VC_LANE0 + vc_rnd() * (VC_LANE1 - VC_LANE0), c.r = 1.4f + vc_rnd() * 1.6f;
      c.c = vc_rnd() < 0.3f ? 1 : 0;  // (1: a darker one)
      return;
    }
}
static void vc_floor_update(float dt) {
  const float v = 74 * (vs.w[VC_VAC] + vs.w[VC_MOP]) + 110 * vs.w[VC_RET], R = VC_R, path = R * 0.84f, step = 9;
  vg.f += v * dt;
  if (vg.f > 100000) {  // (keep the numbers small: everything moves back together)
    vg.f -= 100000, vg.crlast -= 100000;
    for (auto &c : vg.cr) c.u -= 100000;
    for (auto &w : vg.wet) w.u0 -= 100000, w.u1 -= 100000;
    for (auto &g : vg.gl) g.u -= 100000;
  }
  if (!vg.crinit) {  // (the floor already strewn; the lane behind it clean)
    vg.crinit = true, vg.crlast = vg.f;
    for (float u = vc_us(VC_FL_BOT); u < vc_us(VC_FL_TOP - 8); u += step) vc_crumb(u + vc_rnd() * step);
    for (auto &c : vg.cr)
      if (c.on && fabsf(c.x) < path && vc_ys(c.u) > VC_PCY - R) c.on = false;
  }
  while (vg.f - vg.crlast > step) vg.crlast += step, vc_crumb(vc_us(VC_FL_TOP - 8) - vc_rnd() * 4);
  const bool suck = vs.st == VC_VAC;
  const float TY = -R * 0.9f;  // where they go in: its front
  for (auto &c : vg.cr) {
    if (!c.on) continue;
    if (c.fly) {  // pulled to its front, faster and faster
      const float ex = -c.dx, ey = TY - c.dy, d = halo_sqrt(ex * ex + ey * ey);
      c.sp += 700 * dt;
      const float k = d > 0.01f ? fminf(d, c.sp * dt) / d : 1;
      c.dx += ex * k, c.dy += ey * k;
      if (d <= 5 || c.dx * c.dx + c.dy * c.dy <= R * R * 0.9025f) c.on = false;
      continue;
    }
    const float y = vc_ys(c.u);
    if (y > VC_FL_BOT + 4) {
      c.on = false;
      continue;
    }
    if (fabsf(c.x) < path && y > VC_PCY - R - 26 && y < VC_PCY) {
      if (suck) c.fly = true, c.dx = c.x, c.dy = y - VC_PCY, c.sp = 30;
      else if (vs.st == VC_MOP && y > VC_PCY - R * 0.5f) c.on = false;  // (the mop takes it)
    }
  }
  // the wet strip: laid while it mops, from under it; stopped — it rides away
  VcPages &G = vg;
  int live = -1;
  for (int q = 0; q < VC_NWSEG; q++) {
    auto &w = G.wet[q];
    if (w.on && vc_ys(w.u1) >= VC_FL_BOT + 10) w.on = false;
    if (w.on && w.live) live = q;
  }
  if (vs.st == VC_MOP) {
    if (live < 0)
      for (int q = 0; q < VC_NWSEG; q++)
        if (!G.wet[q].on) {
          G.wet[q].on = G.wet[q].live = true, G.wet[q].u0 = vg.f, live = q;
          break;
        }
    if (live >= 0) G.wet[live].u1 = vg.f;
  } else if (live >= 0) G.wet[live].live = false;
  if (vs.st == VC_MOP && vc_rnd() < dt * 5)
    for (auto &g : vg.gl)
      if (!g.on) {
        g.on = true, g.u = vg.f - R * 0.6f - vc_rnd() * 8, g.x = (vc_rnd() - 0.5f) * (R * 1.5f - 18), g.h = 6 + vc_rnd() * 8;
        break;
      }
  for (auto &g : vg.gl)
    if (g.on && vc_ys(g.u) >= VC_FL_BOT) g.on = false;
}
static inline float vc_fla(float y) {  // the floor fades near the top and above the slider
  return vc_clamp((VC_FL_BOT - y) * (1.0f / 80)) * vc_clamp((y - VC_FL_TOP) * (1.0f / 50));
}
static void vc_pages_update(float dt, bool slider_has_finger) {
  const HaloFinger &f = halo_finger;
  vc_finger_real();  // (the pager: the screen's own finger, a page is the screen's width)
  halo_pager_update(vg.pg, dt, !slider_has_finger);
  vc_finger_virtual();
  const float off = vg.pg.off.x;
  // taps on page 2 (the mode) and page 3 (the rooms) — only when that page stands still
  const bool still = !vg.pg.drag && fabsf(off - vg.pg.page) < 0.02f;
  const int on_mode = vc_slot[1], on_rooms = vc_slot[2];
  for (int k = 0; k < 7; k++) {
    const VcRect r = vc_seg(k);
    const bool in = still && vg.pg.page == on_mode && vpt[k < 4 ? VP_SUCT : VP_WATER].on && vc_in(f.x0, f.y0, r.x, r.y, r.w, r.h);
    vg.segp[k].target = in && f.down && !f.dragging ? 0.94f : 1;
    if (in && f.tap) {
      if (k < 4) vg.suction = k;
      else vg.water = k - 4;
    }
    vg.seg[k].target = (k < 4 ? k == vg.suction : k - 4 == vg.water) ? 1 : 0;
    halo_spring_run(vg.seg[k], K_VC_SHOW, dt);
    halo_spring_run(vg.segp[k], K_VC_POP, dt);
  }
  if (still && vg.pg.page == on_rooms && f.tap && vs.st == VC_DOCK)
    for (int i = 0; i < 4; i++)
      if (vpt[VP_ROOM0 + i].on && vc_in(f.x0, f.y0, vc_tile(i).x, vc_tile(i).y, vc_tile(i).w, vc_tile(i).h)) vg.room[i] = !vg.room[i];
  float p[4];
  vc_progress(p);
  int q[4];
  const int n = vc_queue(q);
  for (int i = 0; i < 4; i++) {
    bool sel = false;
    for (int k = 0; k < n; k++) sel |= q[k] == i;
    vg.chk[i].target = sel && p[i] >= 1 ? 1 : 0;
    halo_spring_run(vg.chk[i], K_VC_POP, dt);
  }
  // the vacuum from above
  if (vg.seq != vs.seq) {
    if (vg.seq != 0xFFFF && (vs.st == VC_VAC || vs.st == VC_MOP)) vg.kick.v -= 1.1f;
    vg.seq = vs.seq;
  }
  halo_spring_run(vg.kick, K_VC_POP, dt);
  vg.ba = vc_wrap(vg.ba + dt * (vs.w[VC_VAC] * 16 + vs.w[VC_MOP] * 5 + vs.w[VC_RET] * 8));
  vc_floor_update(dt);
}
// A circle, a ring, an arc — of the vacuum from above, placed through the view
static void vc_c(HaloItem &it, float x, float y, float r, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_CIRCLE, it.x = x, it.y = y, it.r = r, it.color = col, it.alpha = a, it.scale = 1, it.on_black = false;
  halo_view_commit(it, v);
}
static void vc_ring(HaloItem &it, float x, float y, float r, float w, float frac, uint32_t col, uint32_t track, float a, const HaloView &v) {
  it.kind = HI_RING, it.x = x, it.y = y, it.r = r, it.w = w, it.v = frac, it.color = col, it.color2 = track, it.alpha = a;
  it.scale = 1;
  halo_view_commit(it, v);
}
static void vc_arc(HaloItem &it, float x, float y, float r, float hw, float a0, float a1, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_ARC, it.x = x, it.y = y, it.r = r, it.w = hw, it.a0 = a0, it.a1 = a1, it.color = col, it.alpha = a, it.scale = 1;
  halo_view_commit(it, v);
}
static void vc_txt(HaloItem &it, const HaloFont *font, const char *s, float x, float y, int align, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_TEXT, it.font = font, it.text = s, it.x = x, it.y = y, it.align = align, it.color = col, it.alpha = a;
  it.scale = 1, it.on = nullptr;
  halo_view_commit(it, v);
}
static void vc_puck_layout(const HaloView &v, float cx, float cy, float t, uint32_t col) {
  HaloItem *it = vg.ki;
  const float R0 = VC_R, sc = 1 + vg.kick.x, R = R0 * sc, k = R / 100, wd = vs.w[VC_DOCK], work = 1 - wd;
  const VcPart &P = vpt[VP_ROBOT];
  const float on = P.on ? 1 : 0;
  const float ox = cx - VC_PCX;  // (the page's offset)
  // the wet strips: bands, each flat, fading toward the slider; brighter edges
  const float sw = R0 * 1.5f, sx = cx - sw * 0.5f, mopc = VC_COL[VC_MOP];
  for (int q = 0; q < VC_NWSEG; q++) {
    const auto &w = vg.wet[q];
    const float y0 = w.on ? fmaxf(VC_PCY, vc_ys(w.u1)) : 0, y1 = w.on ? fminf(VC_FL_BOT, vc_ys(w.u0)) : 0;
    const float bh = (y1 - y0) * (1.0f / VC_NWBAND);
    for (int b = 0; b < VC_NWBAND; b++) {
      HaloItem *e = it + VC_KI_WET0 + (q * VC_NWBAND + b) * 3;
      const float yb = y0 + b * bh, a = y1 > y0 + 1 ? vc_clamp((VC_FL_BOT - yb - bh * 0.5f) * (1.0f / 110)) : 0;
      for (int z = 0; z < 3; z++) {
        HaloItem &r = e[z];
        r.kind = HI_RRECT, r.y = yb + bh * 0.5f, r.h = bh + 0.5f, r.r = 0, r.color = mopc, r.scale = 1, r.on_black = true;
        r.x = z == 0 ? cx : z == 1 ? sx + 1.5f : sx + sw - 1.5f, r.w = z == 0 ? sw : 3, r.alpha = on * a * (z == 0 ? 0.26f : 0.55f);
        halo_view_commit(r, v);
      }
    }
  }
  for (int q = 0; q < VC_NGL; q++) {
    const auto &g = vg.gl[q];
    HaloItem &r = it[VC_KI_GL0 + q];
    const float y = vc_ys(g.u);
    r.kind = HI_RRECT, r.x = cx + g.x, r.y = y + g.h * 0.5f, r.w = 3, r.h = g.h, r.r = 1.5f, r.color = 0xCFEAFF, r.scale = 1;
    r.alpha = g.on ? on * 0.55f * vc_clamp((VC_FL_BOT - y) * (1.0f / 110)) : 0, r.on_black = false;
    halo_view_commit(r, v);
  }
  // the crumbs: on the floor, or flying into its front (smaller as they go in)
  for (int q = 0; q < VC_NCR; q++) {
    const auto &c = vg.cr[q];
    if (c.on && c.fly) {
      const float ddy = c.dy + R0 * 0.9f, d = halo_sqrt(c.dx * c.dx + ddy * ddy);
      vc_c(it[VC_KI_CR0 + q], cx + c.dx, cy + c.dy, c.r * vc_clamp(d * (1.0f / 40), 0.35f, 1), c.c ? vc_mix(P.c3, 0, 0.18f) : P.c3, 0.95f * on, v);
    } else {
      const float y = vc_ys(c.u);
      vc_c(it[VC_KI_CR0 + q], cx + c.x, y, c.r, c.c ? vc_mix(P.c3, 0, 0.18f) : P.c3, c.on ? on * vc_fla(y) * 0.9f : 0, v);
    }
  }
  (void)ox;
  // the side brushes: three spokes each, a dot halfway and one at the tip
  for (int s = 0; s < 2; s++) {
    const float sg = s ? 1 : -1, a = -1.5707963f + sg * 0.95f, bx = cx + cosf(a) * R * 0.8f, by = cy + sinf(a) * R * 0.8f;
    for (int j = 0; j < 3; j++) {
      const float b = vc_wrap(-vg.ba * sg + j * 2.0943951f + 6.2831853f);  // (each sweeps toward the middle in front)
      vc_c(it[VC_KI_BR0 + s * 6 + j * 2], bx + cosf(b) * 17 * k, by + sinf(b) * 17 * k, 1.6f, P.c2, on, v);
      vc_c(it[VC_KI_BR0 + s * 6 + j * 2 + 1], bx + cosf(b) * 32 * k, by + sinf(b) * 32 * k, 1.6f, P.c2, on, v);
    }
  }
  vc_c(it[VC_KI_BODY], cx, cy, R, P.c, on, v);
  vc_ring(it[VC_KI_RIM], cx, cy, R - 1.5f * k, 3 * k, 1, vc_mix(P.c, 0xFFFFFF, 0.1f), 0, on, v);
  vc_arc(it[VC_KI_BUMP], cx, cy, R - 10 * k, 3.5f * k, -1.1309734f, 1.1309734f, vc_mix(P.c, 0xFFFFFF, 0.06f), on, v);
  vc_arc(it[VC_KI_LED], cx, cy, R - 17 * k, 2.5f * k, 2.7646015f, 3.5185838f, col, on * (0.4f + 0.6f * work), v);  // (steady)
  const float tx = cx, ty = cy - 22 * k;
  vc_c(it[VC_KI_TUR], tx, ty, 27 * k, vc_mix(P.c, 0xFFFFFF, 0.07f), on, v);
  vc_c(it[VC_KI_TURIN], tx, ty, 17 * k, vc_mix(P.c, 0, 0.5f), on, v);
  vc_txt(it[VC_KI_BOLT], &gl_vc_ic16, VC_IC_BOLT, tx, ty, 1, VC_COL[VC_DOCK], on * wd * (0.6f + 0.4f * sinf(vc_wrap(t * 2.4f))), v);
  it[VC_KI_BOLT].scale = k;  // (at the robot's size)
  for (int i = 0; i < 3; i++)
    vc_txt(it[VC_KI_CHEV0 + i], &gl_vc_ic16, VC_IC_DOWN, cx, cy + R0 + 16 + i * 13, 1, VC_COL[VC_RET],
           on * vs.w[VC_RET] * (0.2f + 0.8f * fmaxf(0, sinf(vc_wrap(t * 5 - i * 1.1f + 6.2831853f)))), v);
}
static void vc_pages_layout(const HaloView &v, float t, uint32_t col, char *areabuf) {
  HaloItem *it = vg.gi;
  const float o1 = vc_pager_x(vg.pg, vc_slot[1]), o2 = vc_pager_x(vg.pg, vc_slot[2]);
  const VcPart &LSU = vpt[VP_LSUCT], &LWA = vpt[VP_LWATER];
  vc_txt(it[VC_GI_SUCT], vp_font(VP_LSUCT, &gl_vc_t18), TR(FL_VACUUM, "Suction", "Мощность"), VP_MID[VP_LSUCT][0] + o1 + LSU.dx, VP_MID[VP_LSUCT][1] + LSU.dy, 0, LSU.c, LSU.on ? 1 : 0, v);
  vc_txt(it[VC_GI_WATER], vp_font(VP_LWATER, &gl_vc_t18), TR(FL_VACUUM, "Water", "Вода"), VP_MID[VP_LWATER][0] + o1 + LWA.dx, VP_MID[VP_LWATER][1] + LWA.dy, 0, LWA.c, LWA.on ? 1 : 0, v);
  for (int k = 0; k < 7; k++) {
    HaloItem *s = it + VC_GI_SEG0 + k * VC_SG_N;
    const int q = k < 4 ? VP_SUCT : VP_WATER;
    const VcRect R = vc_seg(k);
    const float x = R.x + o1, y = R.y, w = R.w, h = R.h, K = R.k, ps = vg.segp[k].x, on = vpt[q].on ? 1 : 0;
    const bool first = k == 0 || k == 4, last = k == 3 || k == 6;
    const uint32_t onc = k < 4 ? VC_COL[VC_VAC] : VC_COL[VC_MOP], bg = vc_mix(vpt[q].c, onc, vg.seg[k].x);
    // an end segment: a pill the whole segment (its outer end round) under the inner half with corners of 12 (one
    // color: they read as one shape, no notch where they meet); a middle one — only the body with corners of 12
    const bool end = first || last;
    const float ax = end ? (first ? x + w * 0.75f : x + w * 0.25f) : x + w * 0.5f, aw = end ? w * 0.5f : w;
    s[VC_SG_A].kind = HI_RRECT, s[VC_SG_A].x = ax, s[VC_SG_A].y = y + h * 0.5f, s[VC_SG_A].w = aw, s[VC_SG_A].h = h, s[VC_SG_A].r = 12 * K;
    s[VC_SG_A].color = bg, s[VC_SG_A].alpha = on, s[VC_SG_A].scale = ps, s[VC_SG_A].on_black = true;
    // (scaled by the press from its own middle: the half's middle is not the segment's — put it back toward that)
    if (end && ps != 1) s[VC_SG_A].x = x + w * 0.5f + (ax - x - w * 0.5f) * ps;
    halo_view_commit(s[VC_SG_A], v);
    s[VC_SG_B].kind = HI_RRECT, s[VC_SG_B].x = x + w * 0.5f, s[VC_SG_B].y = y + h * 0.5f, s[VC_SG_B].w = w;
    s[VC_SG_B].h = h, s[VC_SG_B].r = 44 * K, s[VC_SG_B].color = bg, s[VC_SG_B].alpha = end ? on : 0, s[VC_SG_B].scale = ps;
    s[VC_SG_B].on_black = true;
    halo_view_commit(s[VC_SG_B], v);
    vc_txt(s[VC_SG_T], vp_font(q, &gl_vc_t20), k < 4 ? vc_suct(k) : vc_water(k - 4), x + w * 0.5f, y + h * 0.5f, 1,
           vc_mix(VC_TXT, VC_INK, vg.seg[k].x), on, v);
    s[VC_SG_T].scale *= ps;
  }
  float p[4];
  const int cur = vc_progress(p);
  int q[4];
  const int n = vc_queue(q);
  const uint32_t mcol = VC_COL[vs.mode == VC_MOP ? VC_MOP : VC_VAC];
  for (int i = 0; i < 4; i++) {
    HaloItem *s = it + VC_GI_TILE0 + i * VC_TL_N;
    const VcPart &P = vpt[VP_ROOM0 + i];
    const VcRect R = vc_tile(i);
    const float x = R.x + o2, y = R.y, w = R.w, h = R.h, K = R.k, on = P.on ? 1 : 0;
    bool sel = false;
    for (int k = 0; k < n; k++) sel |= q[k] == i;
    const bool chosen = vg.room[i];
    s[VC_TL_EDGE].kind = HI_RRECT, s[VC_TL_EDGE].x = x + w * 0.5f, s[VC_TL_EDGE].y = y + h * 0.5f, s[VC_TL_EDGE].w = w, s[VC_TL_EDGE].h = h;
    s[VC_TL_EDGE].r = 28 * K, s[VC_TL_EDGE].color = chosen ? VC_COL[VC_VAC] : P.c, s[VC_TL_EDGE].alpha = on, s[VC_TL_EDGE].scale = 1;
    s[VC_TL_EDGE].on_black = true;
    halo_view_commit(s[VC_TL_EDGE], v);
    s[VC_TL_BODY] = s[VC_TL_EDGE];
    s[VC_TL_BODY].x = x + w * 0.5f, s[VC_TL_BODY].y = y + h * 0.5f, s[VC_TL_BODY].w = w - 6 * K, s[VC_TL_BODY].h = h - 6 * K;
    s[VC_TL_BODY].r = 25 * K, s[VC_TL_BODY].color = chosen ? vc_mix(P.c, VC_COL[VC_VAC], 0.12f) : P.c, s[VC_TL_BODY].scale = 1;
    s[VC_TL_BODY].alpha = on;
    halo_view_commit(s[VC_TL_BODY], v);
    const float fw = sel ? p[i] * (w - 6 * K) : 0;
    s[VC_TL_FILL].kind = HI_RRECT, s[VC_TL_FILL].x = x + 3 * K + fw * 0.5f, s[VC_TL_FILL].y = y + h * 0.5f, s[VC_TL_FILL].w = fw;
    s[VC_TL_FILL].h = h - 6 * K, s[VC_TL_FILL].r = fw < 50 * K ? fw * 0.5f : 25 * K, s[VC_TL_FILL].color = mcol;
    s[VC_TL_FILL].alpha = fw > 1 ? 0.26f * on : 0, s[VC_TL_FILL].scale = 1, s[VC_TL_FILL].on_black = false;
    halo_view_commit(s[VC_TL_FILL], v);
    vc_txt(s[VC_TL_ICON], &gl_vc_ic28, VC_ROOMS[i].icon, x + 37 * K, y + 37 * K, 1, VC_DATE, on, v);
    s[VC_TL_ICON].scale = K;
    vc_txt(s[VC_TL_NAME], vp_font(VP_ROOM0 + i, &gl_vc_t20), vc_room_name(i), x + 22 * K, y + h - 56 * K, 0, VC_TXT, on, v);
    char *b = areabuf + i * 24;
    if (sel && vs.st != VC_DOCK && i == cur && p[i] < 1) snprintf(b, 24, TR(FL_VACUUM, "%d of %d m\xC2\xB2", "%d из %d м\xC2\xB2"), (int)(p[i] * VC_ROOMS[i].area), VC_ROOMS[i].area);
    else snprintf(b, 24, TR(FL_VACUUM, "%d m\xC2\xB2", "%d м\xC2\xB2"), VC_ROOMS[i].area);
    vc_txt(s[VC_TL_AREA], P.font2 ? P.font2 : &gl_vc_t18, b, x + 22 * K, y + h - 27 * K, 0, VC_DIM, on, v);
    const float ck = vg.chk[i].x;
    vc_c(s[VC_TL_CHK], x + w - 36 * K, y + 36 * K, 18 * K * (ck > 0 ? ck : 0), VC_COL[VC_DOCK], ck > 0.01f ? on : 0, v);
    vc_txt(s[VC_TL_CHKI], &gl_vc_ic16, VC_IC_CHECK, x + w - 36 * K, y + 36 * K, 1, VC_INK, ck > 0.3f ? on : 0, v);
    s[VC_TL_CHKI].scale *= K * (ck > 0 ? ck : 0.01f);
  }
  // the dots: the page you are on — a wider pill (its part: where, how big, its two colors)
  const VcPart &D = vpt[VP_DOTS];
  const float K = D.k;
  for (int i = 0; i < 3; i++) {
    const float near = vc_clamp(1 - fabsf(vg.pg.off.x - i)), dw = (8 + 14 * near) * K;
    float x = VC_VW * 0.5f + D.dx - (3 * 8 + 14 + 2 * 7) * K * 0.5f;
    for (int j = 0; j < i; j++) x += (8 + 14 * vc_clamp(1 - fabsf(vg.pg.off.x - j)) + 7) * K;
    HaloItem &d = it[VC_GI_DOT0 + i];
    d.kind = HI_RRECT, d.x = x + dw * 0.5f, d.y = VP_MID[VP_DOTS][1] + D.dy, d.w = dw, d.h = 8 * K, d.r = 4 * K, d.color = vc_mix(D.c2, D.c, near);
    d.alpha = D.on ? 1 : 0, d.scale = 1, d.on_black = true;
    halo_view_commit(d, v);
  }
}
static void vc_pages_draw() {
  for (int k = 0; k < VC_KI_N; k++) halo_item_draw(vg.ki[k]);
  for (int k = 0; k < VC_GI_N; k++) halo_item_draw(vg.gi[k]);
}

// ---------- the screen (settings.h calls these) ----------
// Each look keeps its own items (the studio's map lays both out in one frame); the vacuum itself is one (vs)
extern const HaloFont gl_vc_t32, gl_vc_t14, gl_vc_n26, gl_vc_n24;
static const VcSlCfg VC_SL_CFG[2] = {{342, 88, 32, 470, {76, 251, 426}, 36, {-1, 0, 0}},
#if VC_ROUND  // (the circle is narrower at the bottom: caps 116 from the middle)
                                     {382, 72, 81, 385, {123, 233, 343}, 31, {123, 233, 329}}};
#elif VC_SQ  // (standing at the right: y 34..428, Vacuum's mark at y 82, Dock's 231, Mop's 380 — counted upward)
                                     {412, 80, 34, 428, {82, 231, 380}, 34, {82, 231, 380}, 1, 462}};
#elif VC_TALL
                                     {412, 80, 34, 376, {76, 205, 334}, 34, {76, 205, 319}}};  // (Popka: words at the marks)
#else
                                     {332, 84, 32, 470, {74, 251, 428}, 35, {74, 251, 410}}};  // (Popka: words at the marks)
#endif
static const FaceLayer *vc_layer;  // the Vacuum layer being laid out or drawn (face.h, settings.h point here): its look — p2
struct VcLook {
  bool ready;
  const HaloFont *tfont;  // the status's font now (its part's: another size — the roll made again)
  VcSlider sl;
  HaloRoll title, bat;
  HaloItem sub, cap, stats, stats2, cap2;  // (round: area left, time right — stats, stats2; their captions cap, cap2)
  HaloSpring show;  // the line of numbers under the status (Pages): shown while it works
  int bat_shown;    // the battery the words show (the roll's, so the line under the status agrees with it)
  char sub_s[64], bat_s[8], stats_s[40], mins_s[8], area_s[4 * 24];
};
#ifndef __EMSCRIPTEN__
// The square: the internal memory is Wi-Fi's and the receiver's Bluetooth (receiver.h), and the two looks are 19.5 KB
// of it — so there they live in the PSRAM, made at the first call (9 Dec 2026). They are read a few times a frame.
// The 2.06 too (9 Dec 2026, the firmware's review): its internal memory is the phone's visits' and the voice's; every board since 20 Dec
#include <new>
static VcLook *vc_looks() {
  static VcLook *q;
  if (!q) {
    q = (VcLook *)heap_caps_malloc_prefer(sizeof(VcLook) * 2, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT);
    if (!q) abort();  // (8 MB of PSRAM, 19.5 KB: never — but not a write through a null pointer)
    new (&q[0]) VcLook(), new (&q[1]) VcLook();
  }
  return q;
}
#else
static VcLook vc_looks_at[2];
static inline VcLook *vc_looks() { return vc_looks_at; }
#endif
static volatile int vc_cmd_page = -1, vc_cmd_go = -1;
static inline uint8_t vc_look_of(const FaceLayer *L) {
  return L && L->p2 > 0.5f ? VC_LOOK_PAGES : VC_LOOK_POPKA;
}
static VcLook &vc_get(uint8_t look) {
  VcLook &l = vc_looks()[look];
  if (!l.ready) {
    l.ready = true;
    vc_slider_begin(l.sl, look == VC_LOOK_PAGES ? &vc_cfg_live : &VC_SL_CFG[look]);
    if (look == VC_LOOK_PAGES) vc_pages_begin();
    else vc_scene_begin();
    l.tfont = &gl_vc_t32;
    halo_roll_init(l.title, gl_vc_t32, "Vacuuming", VC_TALIGN);
    l.bat.tabular = true;
    halo_roll_init(l.bat, gl_vc_n26, "0123456789", 2);
    halo_roll_set(l.title, vc_title(vs.st), false);
    l.bat_shown = (int)vs.bat;
    snprintf(l.bat_s, sizeof l.bat_s, "%d%%", l.bat_shown);
    halo_roll_set(l.bat, l.bat_s, false);
    halo_spring_set(l.show, vs.st != VC_DOCK ? 1 : 0);
  }
  return l;
}
// vac — the status; vac dock|vac|mop|home — as the slider would; vac page 0..2 (Pages)
static void vc_command(const char *a) {
  while (*a == ' ') a++;
  if (!strncmp(a, "page", 4)) vc_cmd_page = atoi(a + 4);
  else if (!strcmp(a, "dock")) vc_cmd_go = VC_DOCK;
  else if (!strcmp(a, "vac")) vc_cmd_go = VC_VAC;
  else if (!strcmp(a, "mop")) vc_cmd_go = VC_MOP;
  else if (!strcmp(a, "home")) vc_cmd_go = VC_RET;
  else LOG("vacuum: %s, battery %d%%, %d m2, %d min", VC_TITLE[vs.st], (int)vs.bat, (int)vs.area, (int)vs.mins);
}
// Every frame: the parts as the screen's layers have them; the modes' colors (the Vacuum layer's color — Vacuum, color2 —
// Mop, color3 — Dock); the robot's place; the slider moved and sized by its part (about the track's middle)
static void vc_parts_apply() {
  vc_parts_read();
  for (auto &p : vpt) p.box[0] = p.box[1] = 0, p.box[2] = p.box[3] = -1;
  if (vc_layer) {
    if (vc_layer->color) VC_COL[VC_VAC] = vc_layer->color;
    if (vc_layer->color2) VC_COL[VC_MOP] = vc_layer->color2;
    if (vc_layer->color3) VC_COL[VC_DOCK] = vc_layer->color3;
  }
  vc_robot_place();
  const VcSlCfg &b = VC_SL_CFG[VC_LOOK_PAGES];
  VcSlCfg &c = vc_cfg_live;
  const float mx = (b.a0 + b.a1) * 0.5f, K = vpt[VP_SLIDER].k;
  c.th = b.th * K, c.kr = b.kr * K;
  if (b.vert) {  // (standing: dx moves it across, dy along — down is less, the marks being counted upward)
    const float dy = vpt[VP_SLIDER].dy;
    auto al = [&](float a) { return mx + (a - mx) * K - dy; };
    c.cross = b.cross + vpt[VP_SLIDER].dx, c.a0 = al(b.a0), c.a1 = al(b.a1);
    for (int k = 0; k < 3; k++) c.det[k] = al(b.det[k]), c.lab[k] = al(b.lab[k]);
    return;
  }
  c.cross = b.cross + vpt[VP_SLIDER].dy;
  c.a0 = vp_x(VP_SLIDER, b.a0, mx), c.a1 = vp_x(VP_SLIDER, b.a1, mx);
  for (int k = 0; k < 3; k++) c.det[k] = vp_x(VP_SLIDER, b.det[k], mx), c.lab[k] = vp_x(VP_SLIDER, b.lab[k], mx);
}
// After the layout: each part's box onto its layer's run — the ones on the page at rest (the editor's page), the others
// nowhere
static void vc_parts_boxes(VcLook &l) {
  for (int k = VC_KI_BR0; k <= VC_KI_TURIN; k++) vp_box(VP_ROBOT, vg.ki[k]);
  for (int c = 0; c < l.title.n; c++) vp_box(VP_TITLE, l.title.c[c].in);
  vp_box(VP_SUB, l.sub), vp_box(VP_STATS, l.stats);
#if VC_ROUND
  vp_box(VP_STATS, l.stats2), vp_box(VP_STATS, l.cap), vp_box(VP_STATS, l.cap2);
#endif
  vp_box(VP_SLIDER, l.sl.it[VC_SI_TRACK]), vp_box(VP_SLIDER, l.sl.it[VC_SI_KNOB]);
  for (int k = 0; k < 3; k++) vp_box(VP_WMOP + k, l.sl.it[VC_SI_LAB0 + k]), vp_box(VP_DOTS, vg.gi[VC_GI_DOT0 + k]);
  vp_box(VP_LSUCT, vg.gi[VC_GI_SUCT]), vp_box(VP_LWATER, vg.gi[VC_GI_WATER]);
  for (int k = 0; k < 7; k++)
    for (int z = 0; z < VC_SG_N; z++) vp_box(k < 4 ? VP_SUCT : VP_WATER, vg.gi[VC_GI_SEG0 + k * VC_SG_N + z]);
  for (int i = 0; i < 4; i++) vp_box(VP_ROOM0 + i, vg.gi[VC_GI_TILE0 + i * VC_TL_N + VC_TL_EDGE]);
  for (int q = VP_TITLE; q <= VP_STATS; q++) {  // (the info's box: its three lines)
    const VcPart &p = vpt[q];
    if (p.box[2] < p.box[0]) continue;
    float *b = vpt[VP_INFO].box;
    if (b[2] < b[0]) memcpy(b, p.box, sizeof(p.box));
    else b[0] = fminf(b[0], p.box[0]), b[1] = fminf(b[1], p.box[1]), b[2] = fmaxf(b[2], p.box[2]), b[3] = fmaxf(b[3], p.box[3]);
  }
  for (int q = 0; q < VP_BLOCK0; q++) {  // (a block's box: all of its page)
    const VcPart &p = vpt[q];
    if (VP_PAGE[q] < 0 || p.box[2] < p.box[0]) continue;
    float *b = vpt[VP_BLOCK0 + VP_PAGE[q]].box;
    if (b[2] < b[0]) memcpy(b, p.box, sizeof(p.box));
    else b[0] = fminf(b[0], p.box[0]), b[1] = fminf(b[1], p.box[1]), b[2] = fmaxf(b[2], p.box[2]), b[3] = fmaxf(b[3], p.box[3]);
  }
  if (!vc_scr) return;
  const int rest = !vg.pg.drag && fabsf(vg.pg.off.x - vg.pg.page) < 0.02f ? vg.pg.page : -1;
  for (int q = 0; q < VP_N; q++) {
    const VcPart &p = vpt[q];
    if (p.layer < 0 || p.layer >= vc_scr->n) continue;
    FaceRun &R = vc_scr->run[p.layer];
    if ((VP_PAGE[q] >= 0 && vc_slot[VP_PAGE[q]] != rest) || p.box[2] < p.box[0]) {
      R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
      continue;
    }
    memcpy(R.box, p.box, sizeof(p.box));
    R.ax = (p.box[0] + p.box[2]) * 0.5f, R.ay = (p.box[1] + p.box[3]) * 0.5f;
  }
}
static void vacuum_build() {
  vc_cfg_live = VC_SL_CFG[VC_LOOK_PAGES];
  K_VC_SNAP = halo_spring(0.28f, 0.62f), K_VC_POP = halo_spring(0.24f, 0.4f), K_VC_SHOW = halo_spring(0.25f, 1);
  vc_sim_begin(VC_DOCK);
  halo_command("vac", vc_command);
}
// Every frame, the screen open or not: the vacuum keeps working (in the frame task — the commands land here)
static void vacuum_tick(float dt) {
  if (vc_heard >= 0) {  // (the house's status is newer than ours: taken as it is, with its version)
    const int h = vc_heard;
    vc_heard = -1;
    if ((int8_t)((h >> 8) - vc_ver) > 0) {
      halo_logf("vacuum: heard %s (version %d, ours %d)", VC_TITLE[h & 3], h >> 8, vc_ver);
      vc_go(h & 3);
      vc_ver = h >> 8;
    }
  }
  if (vc_cmd_go >= 0) {
    const int g = vc_cmd_go;
    vc_cmd_go = -1;
    if (g == VC_RET) {
      if (vs.st == VC_VAC || vs.st == VC_MOP) vc_go(VC_RET);
    } else if (g == VC_DOCK) {
      if (vs.st != VC_DOCK) vc_go(VC_DOCK);
    } else vc_go(g);
  }
  vc_sim(dt);
}
static void vacuum_enter(uint8_t look) {  // opened: the first page, the knob where the status is, the words without rolling
  vc_opened_ms = millis() | 1;
  VcLook &l = vc_get(look);
  vc_slider_begin(l.sl, l.sl.c);
  if (look == VC_LOOK_PAGES) vc_order_read(vc_layer), halo_pager_go(vg.pg, vc_slot[0]), halo_spring_set(vg.pg.off, vc_slot[0]);  // (opens on the status)
  halo_roll_set(l.title, vc_title(vs.st), false);
  l.bat_shown = (int)vs.bat;
  snprintf(l.bat_s, sizeof l.bat_s, "%d%%", l.bat_shown);
  halo_roll_set(l.bat, l.bat_s, false);
  halo_spring_set(l.show, vs.st != VC_DOCK ? 1 : 0);
}
// Still and on top: the finger, the springs, the scene
static void vacuum_update_in(float dt, uint8_t look);
static void vacuum_update(float dt, uint8_t look) {
  vc_finger_virtual();
  vacuum_update_in(dt, look);
  vc_finger_real();
}
static void vacuum_update_in(float dt, uint8_t look) {
  vc_parts_apply();
  VcLook &l = vc_get(look);
  const bool pages = look == VC_LOOK_PAGES;
  if (pages && vc_cmd_page >= 0) halo_pager_go(vg.pg, vc_cmd_page > 2 ? 2 : vc_cmd_page), vc_cmd_page = -1;
  if (pages) vc_order_read(vc_layer);
  const float ox = pages ? vc_pager_x(vg.pg, vc_slot[0]) : 0;
  vc_slider_update(l.sl, dt, ox, !pages || fabsf(vg.pg.off.x - vc_slot[0]) < 0.05f);
  if (pages) vc_pages_update(dt, halo_finger.owner == &l.sl);
  else vc_scene_update(dt);
  halo_roll_set(l.title, vc_title(vs.st));
  if ((int)vs.bat != l.bat_shown) {
    l.bat_shown = (int)vs.bat;
    snprintf(l.bat_s, sizeof l.bat_s, "%d%%", l.bat_shown);
    halo_roll_set(l.bat, l.bat_s);
  }
  halo_roll_update(l.title, dt);
  halo_roll_update(l.bat, dt);
  l.show.target = vs.st != VC_DOCK ? 1 : 0;
  halo_spring_run(l.show, K_VC_SHOW, dt);
}
static void vc_sub_line(VcLook &l, uint8_t look) {
  const int b = l.bat_shown;
  char *o = l.sub_s;
  const int n = sizeof l.sub_s;
  if (vs.st == VC_DOCK) {
    if (b >= 100) snprintf(o, n, "%s", TR(FL_VACUUM, "Ready \xC2\xB7 100%", "Готов \xC2\xB7 100%"));
    else snprintf(o, n, TR(FL_VACUUM, "Charging \xC2\xB7 %d%%", "Заряд \xC2\xB7 %d%%"), b);
  } else if (vs.st == VC_RET) {
    snprintf(o, n, TR(FL_VACUUM, "To the dock \xC2\xB7 %d%%", "На базу \xC2\xB7 %d%%"), b);
  } else if (look == VC_LOOK_PAGES) {
    float p[4];
    const char *room = vc_room_name(vc_progress(p));
    if (vs.st == VC_VAC) snprintf(o, n, "%s \xC2\xB7 %s", room, vc_suct(vg.suction));
    else snprintf(o, n, TR(FL_VACUUM, "%s \xC2\xB7 water %s", "%s \xC2\xB7 вода %s"), room,
             TR(FL_VACUUM, VC_WATER_LC[vg.water], VC_WATER_LC_RU[vg.water]));
  } else {
    snprintf(o, n, TR(FL_VACUUM, "%s \xC2\xB7 %d m\xC2\xB2", "%s \xC2\xB7 %d м\xC2\xB2"), vc_room(vs.area), (int)vs.area);
  }
}
#ifdef HAS_APPHEAD
static AppHead vc_head;  // the top line: the gallery's (apphead.h)
#endif
static void vacuum_layout(const HaloView &v0) {
#ifdef HAS_APPHEAD
  ah_layout(vc_head, TR(FL_VACUUM, "Vacuum", "Пылесос"), 0, 1, v0);
#endif
  const HaloView &v = vc_view(v0);  // (the round 1.75 G held as a rectangle: 502 x 410 shrunk to its screen)
  const uint8_t look = vc_look_of(vc_layer);
  VcLook &l = vc_get(look);
  const float t = (halo_ms() % 600000u) * 0.001f;
  const uint32_t col = vc_state_col();
  const bool pages = look == VC_LOOK_PAGES;
  const float ox = pages ? vc_pager_x(vg.pg, vc_slot[0]) : 0;
  vc_sub_line(l, look);
  if (pages) {
    vc_parts_apply();
    vc_puck_layout(v, VC_PCX + ox, VC_PCY, t, col);
    vc_pages_layout(v, t, col, l.area_s);
    const VcPart &T = vpt[VP_TITLE], &U = vpt[VP_SUB], &N = vpt[VP_STATS];
    const HaloFont *tf = vp_font(VP_TITLE, &gl_vc_t32);
    if (tf != l.tfont) {  // (its size changed: the roll made again with the new font)
      l.tfont = tf;
      halo_roll_init(l.title, *tf, "Vacuuming", VC_TALIGN);
      halo_roll_set(l.title, vc_title(vs.st), false);
    }
    halo_roll_layout(l.title, VP_MID[VP_TITLE][0] + ox + T.dx, VP_MID[VP_TITLE][1] + T.dy, T.c, T.on ? 1 : 0, &halo_black, v);
    vc_txt(l.sub, vp_font(VP_SUB, &gl_vc_t18), l.sub_s, VP_MID[VP_SUB][0] + ox + U.dx, VP_MID[VP_SUB][1] + U.dy, VC_TALIGN, U.c, U.on ? 1 : 0, v);
    const float sh = vc_clamp(l.show.x);
#if VC_ROUND  // (area left of the robot, time right of it, each with its caption under it — about the stats' middle)
    snprintf(l.stats_s, sizeof l.stats_s, TR(FL_VACUUM, "%d m\xC2\xB2", "%d м\xC2\xB2"), (int)vs.area);
    snprintf(l.mins_s, sizeof l.mins_s, "%d", (int)vs.mins);
    const float mx = VP_MID[VP_STATS][0], my = VP_MID[VP_STATS][1], dy = (1 - sh) * 10, a = N.on ? sh : 0;
    const HaloFont *nf = vp_font(VP_STATS, &gl_vc_n24);
    vc_txt(l.stats, nf, l.stats_s, vp_x(VP_STATS, 98, mx) + ox, vp_y(VP_STATS, 156, my) + dy, 1, N.c, a, v);
    vc_txt(l.stats2, nf, l.mins_s, vp_x(VP_STATS, 368, mx) + ox, vp_y(VP_STATS, 156, my) + dy, 1, N.c, a, v);
    vc_txt(l.cap, &gl_vc_t14, TR(FL_VACUUM, "Area", "Площадь"), vp_x(VP_STATS, 98, mx) + ox, vp_y(VP_STATS, 186, my) + dy, 1, VC_DIM, a, v);
    vc_txt(l.cap2, &gl_vc_t14, TR(FL_VACUUM, "min", "мин"), vp_x(VP_STATS, 368, mx) + ox, vp_y(VP_STATS, 186, my) + dy, 1, VC_DIM, a, v);
    l.cap.scale *= N.k, l.cap2.scale *= N.k;
#else
    snprintf(l.stats_s, sizeof l.stats_s, TR(FL_VACUUM, "%d m\xC2\xB2 \xC2\xB7 %d min", "%d м\xC2\xB2 \xC2\xB7 %d мин"), (int)vs.area,
             (int)vs.mins);
    vc_txt(l.stats, vp_font(VP_STATS, &gl_vc_n24), l.stats_s, VP_MID[VP_STATS][0] + ox + N.dx, VP_MID[VP_STATS][1] + N.dy + (1 - sh) * 10, VC_TALIGN, N.c, N.on ? sh : 0, v);
#endif
  } else {
    vc_scene_layout(v, t, col);
    halo_roll_layout(l.title, 48, 84, VC_TXT, 1, &halo_black, v);
    vc_txt(l.sub, &gl_vc_t18, l.sub_s, 48, 118, 0, VC_DIM, 1, v);
    halo_roll_layout(l.bat, 454, 84, VC_TXT, 1, &halo_black, v);
    vc_txt(l.cap, &gl_vc_t14, vs.st == VC_DOCK && l.bat_shown < 100 ? TR(FL_VACUUM, "charging", "заряд") : TR(FL_VACUUM, "battery", "батарея"), 454, 112, 2, VC_DIM, 1, v);
  }
  vc_slider_layout(l.sl, v, ox, t);
  if (pages) vc_parts_boxes(l);
}
// The studio's page (Edit and Try's copies of the engine, each pinned on a page): Pages shows that one, at rest
static void vacuum_pin_page(const FaceScreen &S, int p) {
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_VACUUM && !S.layers[i].hidden && vc_look_of(&S.layers[i]) == VC_LOOK_PAGES) {
      vc_get(VC_LOOK_PAGES);
      const int pg = p < 0 ? 0 : p > 2 ? 2 : p;
      if (vg.pg.page != pg || fabsf(vg.pg.off.x - pg) > 0.001f) halo_pager_go(vg.pg, pg), halo_spring_set(vg.pg.off, pg);
      vc_parts_apply();  // (the knob where its mark is now — the slider moved or sized; no springs while pinned)
      VcLook &l = vc_looks()[VC_LOOK_PAGES];
      if (!l.sl.held) halo_spring_set(l.sl.x, vc_cfg_live.det[vc_det_of(vs.st)]);
      return;
    }
}
static void vacuum_draw() {
  const uint8_t look = vc_look_of(vc_layer);
  VcLook &l = vc_get(look);
  if (look == VC_LOOK_PAGES) {
    vc_pages_draw();
    halo_item_draw(l.stats);
#if VC_ROUND
    halo_item_draw(l.stats2), halo_item_draw(l.cap), halo_item_draw(l.cap2);
#endif
  } else {
    vc_scene_draw();
    halo_roll_draw(l.bat);
    halo_item_draw(l.cap);
  }
  halo_roll_draw(l.title);
  halo_item_draw(l.sub);
  vc_slider_draw(l.sl);
#ifdef HAS_APPHEAD
  ah_draw(vc_head);
#endif
}
