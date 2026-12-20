// shift.h — Liquid and Focus (Layers → Development): the 2.06 held wide's watch face and its notifications — Dot
// flow's screens and gestures — where every element (a clock digit, a word, an icon, a button) is ONE piece that carries
// its picture, not hundreds of dots. A screen change pairs pieces element to element (the same one stays, the same
// slot changes in place — a clock digit into its digit —, then the nearest ones, one to one); a piece left over flows
// into its nearest new element, a missing one grows out of the nearest piece: nothing comes in from beyond the glass.
// The stand "Перетекание" (studio/web/mockups/watch206-shift.html, 27 Nov 2026): the user kept its variants 1 and 2 —
//   Liquid  the element melts into a drop, the drop flows and sets as the new element (a threshold of the blurred
//           field, its edge a pixel soft; drops near each other join and part, a darker rim and a glint)
//   Focus   the element blurs into soft light, the light glides and comes into focus as the new element
// How it is drawn (the board's way of the stand's): every element is a mask of its ink (8 bits, 2 px of margin) and
// four smaller copies of it (mips: each half the last, a 1-2-1 blur), made once from the fonts and kept (SF_MASKS, the
// least used goes). A piece is a box on springs (no overshoot); a blur of σ px reads the copy of level log2(1 + σ/0.6)
// (between two — a blend). Per band piece (both cores): what is sharp (level < 2) is read pixel by pixel; what is
// blurred goes into a coarse field (a cell each 4 × 4 px, sampled once a cell), read back smoothly — the liquid's
// threshold and its edge from the field's slope, a 4 × 4 block far from any edge skipped or filled at once. At rest
// nothing is drawn but where Halo was asked to (a still piece damages nothing).
//
// The layer (FaceLayer): p2 — the look (0 Liquid, 1 Focus) + 4 × the tempo (0 calm, 1 normal, 2 fast); p3 — "bring the
// notifications back" (a count, 0..15: a change acts); k — its size. font — the letters (Cyrillic: Dot morph's), font2
// — the digits (big: the clock's 158 px), font3 — the icons (Dot flow's). Included from face.h after flow.h; only in a
// firmware whose project has it (FN_SHIFT), always in the editor's page. The command "shift": liquid · focus · down ·
// up · left (right to left) · right · tap · hold · refill · stat.
#include <algorithm>
#include <sys/time.h>
#if !defined(__EMSCRIPTEN__) && defined(CONFIG_IDF_TARGET_ESP32S3)
#include "esp32s3/rom/cache.h"  // (Glow / Landing: the next carriers fetched from PSRAM while these are counted — flow.h's way)
#define SK_PRELOAD 1
#endif
// (the sketch is built for size, -Os: this layer's own maths for speed — the drawing's pixels ran 3× slower without)
#pragma GCC push_options
#pragma GCC optimize("O3", "fast-math")

#define SF_W 502.0f  // the design frame: the 2.06 held wide (Dot flow's)
#define SF_H 410.0f
#define SF_CX 251.0f
#define SF_CY 205.0f
#define SF_PIECES 128  // pieces (a screen has 6–12 elements — Focus 2.0: 15–70 letters; leaving ones live a second)
#define SF_LAYERS 4   // pictures a piece carries at once (an interrupted flight keeps the ones still fading)
#define SF_MASKS 220  // element masks kept (every screen's, made ahead while the watch is still — Focus 2.0: each letter's)
#define SF_LV 5       // mip levels: 0 (as it is) .. 4 (1/16)
#define SF_DRAWS 320  // layers drawn a frame
#define SF_ITEMS 24   // elements a screen
#define SF_ELS 96     // elements a screen as applied (Focus 2.0: a word is its letters)
#define SF_RW 64      // a band is drawn in pieces this wide and this tall: each core's grids for one (drawing, below)
#define SF_RH 60
#define SF_HW (SF_RW / 2 + 3)
#define SF_HN (SF_HW * (SF_RH / 2 + 3))
#define SF_QW (SF_RW / 4 + 4)
#define SF_QN (SF_QW * (SF_RH / 4 + 4))
#define SF_EW (SF_RW / 8 + 4)            // (Glow's wide spots: a grid of nodes 8 px apart — every other 4 px node)
#define SF_EN (SF_EW * (SF_RH / 8 + 4))

enum : uint8_t { SFL_LIQUID, SFL_FOCUS, SFL_GLOW, SFL_LAND, SFL_FOCUS2 };  // (Glow, Landing: carriers — below)
static inline bool sf_focusish(int look) { return look == SFL_FOCUS || look == SFL_FOCUS2; }  // (Focus's look: Focus, 2.0)
static inline bool sf_carry(int look) { return look == SFL_GLOW || look == SFL_LAND; }       // (carriers: Glow, Landing)
enum : uint8_t { SFS_FACE, SFS_NOTE, SFS_MENU, SFS_DONE, SFS_GONE, SFS_EMPTY };
static const char *const SF_LOOK_NAMES[] = {"liquid", "focus", "glow", "land", "focus2"};
// the slots: what an element stands for (the same slot in the next screen — it changes in place)
enum : uint8_t { SFT_T0, SFT_T1, SFT_T2, SFT_T3, SFT_COLON, SFT_DAY, SFT_DATE, SFT_WX, SFT_TEMP, SFT_BELL, SFT_COUNT, SFT_ICON, SFT_FROM,
                 SFT_L0, SFT_L1, SFT_L2, SFT_PILL0, SFT_PILL1, SFT_PL0, SFT_PL1, SFT_TICK, SFT_DONE, SFT_DONEL, SFT_NONE };

// the colours, by meaning (Dot flow's)
struct SfC { uint8_t r, g, b; };
static const SfC SFC_TIME = {255, 248, 238}, SFC_COLON = {255, 201, 121}, SFC_DAY = {150, 178, 255}, SFC_CLOUD = {186, 214, 255},
                 SFC_TEMP = {182, 214, 255}, SFC_BELL = {255, 210, 112}, SFC_COUNT = {255, 132, 116}, SFC_DIM = {176, 182, 196},
                 SFC_MINT = {104, 222, 174}, SFC_AMBER = {255, 190, 86}, SFC_BLUE = {124, 178, 255}, SFC_OK = {110, 226, 150};
// the icons (Material Symbols Rounded, filled: studio.py FLOW_ICONS — the same code points)
enum : uint32_t { SFI_RAINY = 0xf176, SFI_BELL = 0xe7f4, SFI_EVENT = 0xe24f, SFI_CART = 0xe547, SFI_CAR = 0xe531, SFI_CHECK = 0xe86c };
// the notifications (Dot flow's, the user's order); a no-break space keeps "в 15:00" on one line
struct SfNote {
  uint32_t icon;
  SfC col;
  const char *from, *text;
  const char *btn[2];
  uint8_t nb;
};
static const SfNote SF_NOTES[3] = {
    {SFI_EVENT, SFC_BLUE, "Календарь", "Встреча в\xC2\xA0" "15:00 перенесена", {"Подтвердить", nullptr}, 1},
    {SFI_CART, SFC_MINT, "Мама", "Слава, не\xC2\xA0забудь купить молоко!", {"Купил", "Окей"}, 2},
    {SFI_CAR, SFC_AMBER, "Аня", "Слава, я\xC2\xA0уже выехала", {"Окей", nullptr}, 1}};
static const char *const SF_DAYS[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
// the notifications in English (lang.h: TR — the layer's language; the Russian above): from, the text, the buttons
static const char *const SF_NOTES_EN[3][4] = {{"Calendar", "Meeting at\xC2\xA0" "15:00 moved", "Confirm", nullptr},
                                              {"Mom", "Slava, don't forget to\xC2\xA0" "buy milk!", "Bought it", "OK"},
                                              {"Anya", "Slava, I'm on my\xC2\xA0" "way", "OK", nullptr}};
static inline const char *sf_nfrom(int n) { return TR(FL_SHIFT, SF_NOTES_EN[n][0], SF_NOTES[n].from); }
static inline const char *sf_ntext(int n) { return TR(FL_SHIFT, SF_NOTES_EN[n][1], SF_NOTES[n].text); }
static inline const char *sf_nbtn(int n, int k) { return TR(FL_SHIFT, SF_NOTES_EN[n][2 + k], SF_NOTES[n].btn[k]); }

// ================= The data =================
struct SfMip {
  int16_t w, h;  // level k covers the ink box and 2 of its cells round it: w = ⌈W / 2^k⌉ + 4
  uint8_t *d;
};
struct SfMask {
  uint32_t key;
  int16_t iw, ih;  // the ink box, whole px
  int16_t ox, oy;  // its corner from the pen (x) and the baseline (y), whole px
  uint8_t nl;
  SfMip mip[SF_LV];
  uint32_t used;   // the frame it was last wanted (the least used goes first)
};
struct SfEl {        // an element of a screen
  uint32_t key;      // what and where: the next screen has it — it stays as it is
  uint8_t slot;
  SfMask *m;
  float cx, cy;      // its ink box's middle (the design frame)
  SfC col;
  float a;
  bool pill;
  float em;          // (its size: Landing's dots are as far apart as Dot flow's for it)
  uint32_t gkey;     // (Focus 2.0: the word it is a letter of — Dot flow's group; an element on its own: its key)
};
struct SfLayer {
  SfEl el;
  float a, a0;
  int8_t dir;  // −1 fading out, +1 coming in, 0 steady
  float sh0;   // (a leaving one: how much of it was its sharp self when it began to leave)
};
struct SfPiece {     // a box on springs carrying its pictures
  float x, y, w, h, vx, vy, vw, vh, tx, ty, tw, th;
  SfLayer l[SF_LAYERS];
  uint8_t nl;
  bool used, dying, was;
  float tau, delay, melt0;
  float hold;        // (Focus 2.0: its own delay — it waits to move, its clock runs: it goes soft with the others)
  SfEl main;         // what it stands for now
  float bb[4], pbb[4];  // what it covers on screen: this frame, the last one drawn
  float lx, ly;         // (shift trace: where it was the last frame)
  uint8_t ghost;        // 1 — the light of a deleted notification's icon on its way into the bell (a set curve)
  bool fxon;            // (a scripted curve drew it this frame — the bell's swing or glow: its band is redrawn)
  float durk;           // its flight's length × this (0 — as the tempo says)
  float path[8];        // (a ghost: its curve — p0, p1, p2 — and its size at the start)
};
struct SfDraw {      // a layer as this frame draws it
  const SfMask *m;
  float X, Y;        // its middle on screen
  float isx, isy;    // ink px a screen px
  float x0, y0, x1, y1;
  uint8_t mode, k0;  // 0 — as it is (whole pixels), 1 — the 2 px grid (level ≥ 1), 2 — the 4 px grid (level ≥ 2), 3 — still
                     // but turned or off by less than a pixel (the bell ringing): level 0 read smoothly
  float fr, a, melt;  // a blend into level k0 + 1; alpha; melt
  float r5, g6, b5;  // its colour in 565 units
  int16_t ix, iy;    // (as it is: its level 0's corner on screen)
  float cs, sn;      // (mode 3: turned by this)
};
struct SfItem {      // what a screen is made of, before its mask
  uint8_t font;      // 0 letters, 1 digits, 2 icons, 3 a button
  const char *s;
  uint32_t code;
  float x, y, em;    // the pen and the baseline (a button: its corner), whole px
  float w, h;        // (a button's size)
  SfC col;
  float a;
  uint8_t slot;
};
struct SfOpt {
  bool local, inplace;
  int dir, vert;     // the swipe's way: −1 left to right, +1 right to left; down +1, up −1
  float atx, aty;    // where the finger touched
};
struct SfApplyTmp {  // sf_apply's working lists (here, not on the frame task's 6 KB stack)
  bool fc[SF_PIECES], fe[SF_ELS], leave[SF_PIECES];
  int live[SF_PIECES], pc_[SF_ELS], pe_[SF_ELS];
  // (Focus 2.0's pairing: the lists it ranks, what grows out of what, what goes into what; the words' middles)
  int cl[SF_PIECES], el[SF_ELS], gE[SF_ELS], gS[SF_ELS], rC[SF_PIECES], rE[SF_PIECES];
  float ck[SF_PIECES], ek[SF_ELS];
  uint32_t ngk[SF_ELS], ogk[SF_PIECES];
  float ngx[SF_ELS], ngy[SF_ELS], ogx[SF_PIECES], ogy[SF_PIECES];
  int ngn[SF_ELS], ogn[SF_PIECES], ogto[SF_PIECES], eg[SF_ELS], cg[SF_PIECES];
  float px[SF_PIECES], py[SF_PIECES], pw[SF_PIECES], ph[SF_PIECES], pvx[SF_PIECES], pvy[SF_PIECES];  // (before any turns)
};
struct SkRun;
struct SfRun {
  struct SkRun *sk;    // Glow and Landing: their carriers (made when one of them is first shown)
  SfPiece pc[SF_PIECES];
  SfEl els[SF_ELS];  // a screen's elements as they are applied (one screen at a time; off the stack)
  uint32_t rng;      // (Focus 2.0: each letter's own delay and curl)
  SfApplyTmp at_;
  SfMask *masks[SF_MASKS];
  int nmask;
  SfDraw dr[SF_DRAWS];
  int ndr;
  int look, tempo, lp2, lp3;
  bool seen;
  uint8_t scr, scr_n;
  const char *scr_label;
  uint8_t unread[3], nunread;
  float pills[2][4];
  const char *plabel[2];
  int npills;
  int after;  // the next step once every piece has landed and `after_wait` s after: 1 — the tick's delete
  float after_wait, after_at;
  float home_at;     // "no notifications" shown: the face again at this time (as a swipe up would; 0 — none)
  bool bell_on;      // the bell rings since bell_t0 (the light of a deleted one got to it), its glow of bell_gcol
  float bell_t0;
  SfC bell_gcol;
  bool claimed, held;
  float atx, aty;
  bool at_set;
  float cx, cy, sc;
  HaloView v;
  uint32_t vh;
  float t;
  uint32_t ms, frame;
  int minute, pre_i, calm;
  float box[4];
  // shift stat's counters: layout µs, draw µs (both cores' bands), grid nodes
  uint32_t us_lay, us_lay_max, us_n, draw_frame_max, built_us_max, nbuilt;
  volatile uint32_t draw_us;
  uint32_t draw_last;
};
static int32_t *sf_buf[2];  // each core's grids for a band piece: the 2 px one and the 4 px one, 5 channels each
static bool sf_buf_in;    // (in internal RAM)
static volatile uint32_t sf_cmd_seq, sf_cmd_cells;
static volatile int sf_cmd_gesture, sf_cmd_look = -1;
static uint32_t sf_t_fill[2], sf_t_comp[2], sf_t_blit[2], sf_n_blocks[2];  // (each core its own: the stat sums them)
static uint32_t sf_n_kind[2][4];  // (blocks: solid, flat, edge, dropped after the colour)
static uint8_t sf_rim[78];   // the light over the threshold (0..77) → how much darker the rim is (77 at the edge … 0)
static volatile bool sf_cmd_stat, sf_cmd_refill, sf_cmd_bench, sf_cmd_trace;
// shift trace: 160 frames from the command — each one's time, how far the pieces moved (the most, px), how many still move,
// the least flight progress, soft layers drawn, the frame before's drawing (µs, both cores)
struct SfTr { uint16_t ms, dt; float d; uint8_t moving, soft; float tau; uint32_t draw; };
static SfTr *sf_tr;
static int sf_tr_n = -1;
static uint32_t sf_tr_t0;

static inline float sf_c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float sf_lerp(float a, float b, float u) { return a + (b - a) * u; }
static inline float sf_smooth(float a, float b, float u) { const float x = sf_c01((u - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float sf_rsqrt(float x) {  // 1/√x: the bits' trick and two Newton steps (as halo_sqrt)
  union { float f; uint32_t i; } u = {x};
  u.i = 0x5f3759df - (u.i >> 1);
  float y = u.f;
  y = y * (1.5f - 0.5f * x * y * y);
  return y * (1.5f - 0.5f * x * y * y);
}
static inline float sf_rcp(float x) { const float y = sf_rsqrt(x); return y * y; }  // (x > 0)
static inline float sf_ss(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }  // (smoothstep of 0..1)
static inline uint32_t sf_fnv(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t sf_hash_str(uint32_t h, const char *s) { while (*s) h = sf_fnv(h, (uint8_t)*s++); return h; }

// ================= The fonts =================
static inline const HaloFont *sf_font(const FaceLayer &L, int f) { return f == 0 ? L.font : f == 1 ? L.font2 : L.font3; }
static inline uint32_t sf_code(uint32_t c) { return c == 0xA0 ? ' ' : c; }  // (a no-break space: a space's width)
static float sf_adv(const HaloFont *f, uint32_t code, float em) {
  const HaloMask *m = f ? halo_glyph(*f, sf_code(code)) : nullptr;
  return m ? m->adv * em / f->size : em * 0.3f;
}
static float sf_width(const HaloFont *f, const char *s, float em) {
  float w = 0;
  while (*s) w += sf_adv(f, halo_utf8_next(s), em);
  return w;
}
static float sf_cell(const HaloFont *f, float em) {
  float w = 0;
  for (uint32_t c = '0'; c <= '9'; c++) w = fmaxf(w, sf_adv(f, c, em));
  return w;
}
static float sf_cap(const HaloFont *f, float em) {  // the digits' height over the baseline
  const HaloMask *m = f ? halo_glyph(*f, '0') : nullptr;
  return m ? (f->ascent - m->oy) * em / f->size : em * 0.72f;
}
static void sf_ink(const HaloFont *f, uint32_t code, float em, float &top, float &bot, float &x0, float &x1) {  // an icon's
  const HaloMask *m = f ? halo_glyph(*f, code) : nullptr;
  if (!m) { top = em * 0.8f, bot = 0, x0 = 0, x1 = em; return; }
  const float g = em / f->size;
  top = (f->ascent - m->oy) * g, bot = (m->oy + m->h - f->ascent) * g, x0 = m->ox * g, x1 = (m->ox + m->w) * g;
}

// ================= Masks =================
static SfMask *sf_mask_alloc(uint32_t key, int w0, int h0) {
  if (w0 < 1) w0 = 1;
  if (h0 < 1) h0 = 1;
  size_t bytes = 0;
  int ws[SF_LV], hs[SF_LV];
  for (int k = 0; k < SF_LV; k++) {
    ws[k] = ((w0 + (1 << k) - 1) >> k) + 4, hs[k] = ((h0 + (1 << k) - 1) >> k) + 4;
    bytes += (size_t)ws[k] * hs[k];
  }
  SfMask *M = (SfMask *)heap_caps_calloc(1, sizeof(SfMask) + bytes, MALLOC_CAP_SPIRAM);
  if (!M) return nullptr;
  M->key = key, M->iw = w0, M->ih = h0, M->nl = SF_LV;
  uint8_t *p = (uint8_t *)(M + 1);
  for (int k = 0; k < SF_LV; k++) M->mip[k] = {(int16_t)ws[k], (int16_t)hs[k], p}, p += (size_t)ws[k] * hs[k];
  return M;
}
// The smaller copies: level k from k − 1 — a cell is the mean of its four (level k − 1's cells 2j − 2 and 2j − 1: both
// keep 2 cells of margin), then a 1-2-1 blur across and down
static void sf_mips(SfMask *M) {
  for (int k = 1; k < M->nl; k++) {
    const SfMip &P = M->mip[k - 1];
    SfMip &Q = M->mip[k];
    uint16_t *t = (uint16_t *)heap_caps_malloc((size_t)Q.w * Q.h * 2 * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    if (!t) return;
    uint16_t *u = t + Q.w * Q.h;
    auto at = [&](int x, int y) -> int { return x < 0 || y < 0 || x >= P.w || y >= P.h ? 0 : P.d[y * P.w + x]; };
    for (int j = 0; j < Q.h; j++)
      for (int i = 0; i < Q.w; i++)
        t[j * Q.w + i] = at(2 * i - 2, 2 * j - 2) + at(2 * i - 1, 2 * j - 2) + at(2 * i - 2, 2 * j - 1) + at(2 * i - 1, 2 * j - 1);
    for (int j = 0; j < Q.h; j++)
      for (int i = 0; i < Q.w; i++) {
        const int o = j * Q.w + i;
        u[o] = (uint16_t)((2 * t[o] + (i > 0 ? t[o - 1] : 0) + (i < Q.w - 1 ? t[o + 1] : 0)) >> 2);
      }
    for (int j = 0; j < Q.h; j++)
      for (int i = 0; i < Q.w; i++) {
        const int o = j * Q.w + i, v = (2 * u[o] + (j > 0 ? u[o - Q.w] : 0) + (j < Q.h - 1 ? u[o + Q.w] : 0)) >> 4;
        Q.d[o] = (uint8_t)(v > 255 ? 255 : v);
      }
    free(t);
  }
}
static inline int sf_nib(const HaloMask *m, int bpr, int x, int y) {
  if (x < 0 || y < 0 || x >= m->w || y >= m->h) return 0;
  const uint8_t q = m->bits[y * bpr + (x >> 1)];
  return x & 1 ? q & 15 : q >> 4;
}
// A word or an icon at its em: its glyphs (16 levels each, at the font's size) read smoothly into level 0 — a few
// reads a pixel when it is made smaller, so it keeps its weight
static SfMask *sf_mask_text(const HaloFont *f, const char *s, uint32_t code, float em, uint32_t key) {
  if (!f) return nullptr;
  const float g = em / f->size, ig = 1 / g;
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, pen = 0;
  {
    const char *p = s;
    for (uint32_t c = p ? halo_utf8_next(p) : code; c; c = p && *p ? halo_utf8_next(p) : 0) {
      const HaloMask *m = halo_glyph(*f, sf_code(c));
      if (m && m->bits && m->w > 0) {
        const float gx = pen + m->ox * g, gy = (m->oy - f->ascent) * g;
        x0 = fminf(x0, gx), y0 = fminf(y0, gy), x1 = fmaxf(x1, gx + m->w * g), y1 = fmaxf(y1, gy + m->h * g);
      }
      pen += sf_adv(f, c, em);
      if (!p) break;
    }
  }
  if (x1 <= x0) return nullptr;
  const int bx = halo_floor(x0), by = halo_floor(y0), w0 = (int)ceilf(x1) - bx, h0 = (int)ceilf(y1) - by;
  SfMask *M = sf_mask_alloc(key, w0, h0);
  if (!M) return nullptr;
  M->ox = bx, M->oy = by;
  const SfMip &Z = M->mip[0];
  const int ns = g < 0.7f ? (int)(0.7f * ig) + 1 > 4 ? 4 : (int)(0.7f * ig) + 1 : 1;
  const float st = 1.0f / ns, inv = 17.0f / (ns * ns);
  pen = 0;
  const char *p = s;
  for (uint32_t c = p ? halo_utf8_next(p) : code; c; c = p && *p ? halo_utf8_next(p) : 0) {
    const HaloMask *m = halo_glyph(*f, sf_code(c));
    if (m && m->bits && m->w > 0) {
      const int bpr = (m->w + 1) / 2;
      const float gx = pen + m->ox * g, gy = (m->oy - f->ascent) * g;
      const int i0 = halo_floor(gx - bx) + 1, i1 = (int)(gx + m->w * g - bx) + 3, j0 = halo_floor(gy - by) + 1, j1 = (int)(gy + m->h * g - by) + 3;
      for (int j = j0 < 0 ? 0 : j0; j <= j1 && j < Z.h; j++)
        for (int i = i0 < 0 ? 0 : i0; i <= i1 && i < Z.w; i++) {
          float acc = 0;
          for (int sy = 0; sy < ns; sy++) {
            const float v = (by + j - 2 + (sy + 0.5f) * st - gy) * ig - 0.5f;
            const int yv = halo_floor(v);
            const float ay = v - yv;
            for (int sx = 0; sx < ns; sx++) {
              const float u = (bx + i - 2 + (sx + 0.5f) * st - gx) * ig - 0.5f;
              const int xu = halo_floor(u);
              const float ax = u - xu;
              const float a0 = sf_nib(m, bpr, xu, yv) + (sf_nib(m, bpr, xu + 1, yv) - sf_nib(m, bpr, xu, yv)) * ax;
              const float a1 = sf_nib(m, bpr, xu, yv + 1) + (sf_nib(m, bpr, xu + 1, yv + 1) - sf_nib(m, bpr, xu, yv + 1)) * ax;
              acc += a0 + (a1 - a0) * ay;
            }
          }
          const int add = (int)(acc * inv + 0.5f), o = j * Z.w + i, vv = Z.d[o] + add;
          Z.d[o] = (uint8_t)(vv > 255 ? 255 : vv);
        }
    }
    pen += sf_adv(f, c, em);
    if (!p) break;
  }
  sf_mips(M);
  return M;
}
static float sf_sd_rrect(float x, float y, float hw, float hh, float r) {  // from the middle
  const float qx = fabsf(x) - hw + r, qy = fabsf(y) - hh + r, mx = qx > 0 ? qx : 0, my = qy > 0 ? qy : 0;
  const float in = qx > qy ? qx : qy;
  return (in < 0 ? in : 0) + halo_sqrt(mx * mx + my * my) - r;
}
static SfMask *sf_mask_pill(int w, int h, float th, uint32_t key) {  // a button's outline
  SfMask *M = sf_mask_alloc(key, w, h);
  if (!M) return nullptr;
  M->ox = M->oy = 0;
  const SfMip &Z = M->mip[0];
  const float hw = w * 0.5f, hh = h * 0.5f;
  for (int j = 0; j < Z.h; j++)
    for (int i = 0; i < Z.w; i++) {
      const float x = i - 2 + 0.5f - hw, y = j - 2 + 0.5f - hh;
      const float out = sf_c01(0.5f - sf_sd_rrect(x, y, hw, hh, hh)), in = sf_c01(0.5f + sf_sd_rrect(x, y, hw - th, hh - th, hh - th));
      Z.d[j * Z.w + i] = (uint8_t)((out < in ? out : in) * 255 + 0.5f);
    }
  sf_mips(M);
  return M;
}
static uint32_t sf_item_mask_key(const SfItem &it) {
  uint32_t h = sf_fnv(2166136261u, it.font);
  if (it.font == 3) return sf_fnv(sf_fnv(h, (uint32_t)it.w), (uint32_t)it.h);
  h = it.s ? sf_hash_str(h, it.s) : sf_fnv(h, it.code);
  return sf_fnv(h, (uint32_t)lroundf(it.em * 10));
}
static bool sk_mask_in_use(const SfRun &M, const SfMask *m);
static bool sf_mask_in_use(const SfRun &M, const SfMask *m) {
  if (sk_mask_in_use(M, m)) return true;
  for (int c = 0; c < SF_PIECES; c++) {
    const SfPiece &P = M.pc[c];
    if (!P.used) continue;
    if (P.main.m == m) return true;
    for (int k = 0; k < P.nl; k++) if (P.l[k].el.m == m) return true;
  }
  return false;
}
static SfMask *sf_mask_get(SfRun &M, const FaceLayer &L, const SfItem &it) {
  const uint32_t key = sf_item_mask_key(it);
  for (int k = 0; k < M.nmask; k++)
    if (M.masks[k]->key == key) return M.masks[k]->used = M.frame, M.masks[k];
  const uint32_t t0 = micros();
  SfMask *m = it.font == 3 ? sf_mask_pill((int)it.w, (int)it.h, 5, key) : sf_mask_text(sf_font(L, it.font), it.s, it.code, it.em, key);
  if (!m) return nullptr;
  m->used = M.frame;
  const uint32_t us = micros() - t0;
  M.built_us_max = us > M.built_us_max ? us : M.built_us_max, M.nbuilt++;
  if (M.nmask == SF_MASKS) {  // (full: the least used one nobody carries goes)
    int best = -1;
    for (int k = 0; k < M.nmask; k++)
      if (!sf_mask_in_use(M, M.masks[k]) && (best < 0 || M.masks[k]->used < M.masks[best]->used)) best = k;
    if (best < 0) { free(m); return nullptr; }
    free(M.masks[best]);
    M.masks[best] = M.masks[--M.nmask];
  }
  M.masks[M.nmask++] = m;
  return m;
}

// ================= The screens =================
static bool sf_now(struct tm &tm) {
  if (!halo_clock_valid()) {
    memset(&tm, 0, sizeof tm);
    tm.tm_hour = 10, tm.tm_min = 8 + halo_ms() / 60000 % 50, tm.tm_mday = 27, tm.tm_wday = 5;
    return false;
  }
  const time_t now = time(nullptr) + fc_offset;
  localtime_r(&now, &tm);
  return true;
}
struct SfBuild {
  SfItem it[SF_ITEMS];
  int n;
  char lines[3][96];
  char cnt[4], date[4];
};
static SfBuild sf_b, sf_pb;  // (one screen at a time; another for the screens made ahead — not on the frame task's stack)
static void sf_add(SfBuild &b, uint8_t font, const char *s, uint32_t code, float x, float y, float em, SfC col, uint8_t slot, float a = 1) {
  if (b.n >= SF_ITEMS) return;
  SfItem &it = b.it[b.n++];
  it = {};
  it.font = font, it.s = s, it.code = code, it.x = roundf(x), it.y = roundf(y), it.em = em, it.col = col, it.a = a, it.slot = slot;
}
static void sf_at(SfBuild &b, const FaceLayer &L, uint8_t font, const char *s, float cx, float y, float em, SfC col, uint8_t slot, float a = 1) {
  sf_add(b, font, s, 0, cx - sf_width(sf_font(L, font), s, em) / 2, y, em, col, slot, a);
}
static void sf_icon(SfBuild &b, const FaceLayer &L, uint32_t code, float cx, float cy, float em, SfC col, uint8_t slot) {
  float top, bot, x0, x1;
  sf_ink(L.font3, code, em, top, bot, x0, x1);
  sf_add(b, 2, nullptr, code, cx - (x0 + x1) / 2, cy + (top - bot) / 2, em, col, slot);
}
static void sf_bell(SfRun &M, SfBuild &b, const FaceLayer &L) {  // the bell and its count, top right
  snprintf(b.cnt, sizeof b.cnt, "%d", M.nunread);
  // (the bell stands still whatever the count: the pair is centred on the widest digit's cell, the digit in its middle —
  // centred on the digit's own width, a narrow "1" moved the bell a pixel or two and it blurred for a moment)
  const float IE = 40, DE = 34, gap = 5, iw = sf_adv(L.font3, SFI_BELL, IE), cw = sf_width(L.font2, b.cnt, DE);
  float cell = cw;
  for (char d = '0'; d <= '9'; d++) {
    const char one[2] = {d, 0};
    const float w = sf_width(L.font2, one, DE);
    cell = w > cell ? w : cell;
  }
  const float cx = 404, cy = 66, x0 = cx - (iw + gap + cell) / 2;
  sf_icon(b, L, SFI_BELL, x0 + iw / 2, cy, IE, SFC_BELL, SFT_BELL);
  sf_add(b, 1, b.cnt, 0, x0 + iw + gap + (cell - cw) / 2, cy + sf_cap(L.font2, DE) / 2, DE, SFC_COUNT, SFT_COUNT);
}
static int sf_fit(const FaceLayer &L, const char *str, float maxw, float maxh, SfBuild &b, float &em) {  // lines of a text
  for (em = 44; em >= 26; em -= 2) {
    int n = 0;
    char cur[96] = "";
    bool ok = true;
    const char *p = str;
    while (*p && ok) {
      const char *q = strchr(p, ' ');
      const int len = q ? (int)(q - p) : (int)strlen(p);
      char word[96];
      snprintf(word, sizeof word, "%.*s", len, p);
      char t[192];
      snprintf(t, sizeof t, "%s%s%s", cur, *cur ? " " : "", word);
      if (sf_width(L.font, t, em) <= maxw && strlen(t) < sizeof cur) snprintf(cur, sizeof cur, "%s", t);
      else {
        if (*cur) {
          if (n == 3) { ok = false; break; }
          snprintf(b.lines[n++], sizeof b.lines[0], "%s", cur);
        }
        snprintf(cur, sizeof cur, "%s", word);
        if (sf_width(L.font, cur, em) > maxw) ok = false;
      }
      p = q ? q + 1 : p + len;
    }
    if (ok && *cur) {
      if (n == 3) ok = false;
      else snprintf(b.lines[n++], sizeof b.lines[0], "%s", cur);
    }
    if (ok && n * em * 1.16f <= maxh) return n;
  }
  em = 26;
  snprintf(b.lines[0], sizeof b.lines[0], "%s", str);
  return 1;
}
static void sf_build(SfRun &M, const FaceLayer &L, uint8_t s, int n, const char *label, SfBuild &b) {
  b.n = 0;
  if (s == SFS_FACE) {  // the Big face (the user's pick in Dot flow): the clock, under it the date and the weather
    struct tm tm;
    sf_now(tm);
    char hm[5];
    snprintf(hm, sizeof hm, "%02d%02d", tm.tm_hour, tm.tm_min);
    static char dig[4][2];
    const float E = 158, cell = sf_cell(L.font2, E), colw = sf_adv(L.font2, ':', E) * 0.92f, wmain = cell * 4 + colw;
    const float x0 = SF_CX - wmain / 2 + 2, base = (SF_CY - 22) + sf_cap(L.font2, E) / 2;
    const float cx[4] = {x0 + cell / 2, x0 + cell * 1.5f, x0 + cell * 2 + colw + cell / 2, x0 + cell * 3.5f + colw};
    for (int k = 0; k < 4; k++) dig[k][0] = hm[k], dig[k][1] = 0, sf_at(b, L, 1, dig[k], cx[k], base, E, SFC_TIME, SFT_T0 + k);
    sf_at(b, L, 1, ":", x0 + cell * 2 + colw / 2, base, E, SFC_COLON, SFT_COLON);
    // "FRI 27" right of the middle's left, the rain and "22°" from its right (0.9 of Dot flow's sizes)
    const float s9 = 0.9f, e1 = 27, e2 = 36, y = 356;
    const char *day = TR(FL_SHIFT, SF_DAYS[tm.tm_wday % 7], RU_WD2[tm.tm_wday % 7]);
    snprintf(b.date, sizeof b.date, "%d", tm.tm_mday);
    const float dw = sf_width(L.font, day, e1), total = dw + 9 * s9 + sf_width(L.font2, b.date, e2), dx0 = SF_CX - 16 - total;
    sf_add(b, 0, day, 0, dx0, y, e1, SFC_DAY, SFT_DAY);
    sf_add(b, 1, b.date, 0, dx0 + dw + 9 * s9, y, e2, SFC_TIME, SFT_DATE);
    const float ie = 43, iw = sf_adv(L.font3, SFI_RAINY, ie), wx0 = SF_CX + 16;
    sf_icon(b, L, SFI_RAINY, wx0 + iw / 2, y - sf_cap(L.font2, e2) / 2 - 2 * s9, ie, SFC_CLOUD, SFT_WX);
    sf_add(b, 1, "22°", 0, wx0 + iw + 8 * s9, y, e2, SFC_TEMP, SFT_TEMP);
    return;
  }
  sf_bell(M, b, L);
  if (s == SFS_NOTE) {
    const SfNote &N = SF_NOTES[n % 3];
    sf_icon(b, L, N.icon, SF_CX, 104, 64, N.col, SFT_ICON);
    sf_at(b, L, 0, sf_nfrom(n % 3), SF_CX, 172, 26, SFC_DIM, SFT_FROM, 0.9f);
    float em;
    const int nl = sf_fit(L, sf_ntext(n % 3), 430, 130, b, em);
    const float lh = em * 1.16f, y0 = 268 - (nl - 1) * lh / 2 + em * 0.36f;
    for (int k = 0; k < nl; k++) sf_at(b, L, 0, b.lines[k], SF_CX, y0 + k * lh, em, SFC_TIME, SFT_L0 + k);
  } else if (s == SFS_MENU) {  // held: the notification turns into its buttons (the bell stays)
    const SfNote &N = SF_NOTES[n % 3];
    static const float one[4] = {126, 168, 250, 84}, two[2][4] = {{36, 168, 208, 84}, {258, 168, 208, 84}};
    M.npills = N.nb;
    for (int k = 0; k < N.nb; k++) {
      const float *P = N.nb == 1 ? one : two[k];
      const char *btn = sf_nbtn(n % 3, k);
      memcpy(M.pills[k], P, sizeof M.pills[k]), M.plabel[k] = btn;
      if (b.n < SF_ITEMS) {
        SfItem &it = b.it[b.n++];
        it = {};
        it.font = 3, it.x = P[0], it.y = P[1], it.w = P[2], it.h = P[3], it.col = N.col, it.a = 1, it.slot = SFT_PILL0 + k;
      }
      float em = 34;
      while (em > 22 && sf_width(L.font, btn, em) > P[2] - 40) em -= 2;
      sf_at(b, L, 0, btn, P[0] + P[2] / 2, P[1] + P[3] / 2 + em * 0.36f, em, SFC_TIME, SFT_PL0 + k);
    }
  } else if (s == SFS_DONE) {
    sf_icon(b, L, SFI_CHECK, SF_CX, 128, 84, SFC_OK, SFT_TICK);
    sf_at(b, L, 0, TR(FL_SHIFT, "Confirmed", "Подтверждено"), SF_CX, 236, 40, SFC_TIME, SFT_DONE);
    if (label && strcmp(label, sf_nbtn(0, 0))) sf_at(b, L, 0, label, SF_CX, 284, 26, SFC_DIM, SFT_DONEL, 0.9f);
  } else if (s == SFS_EMPTY) {
    sf_at(b, L, 0, TR(FL_SHIFT, "No notifications", "Уведомлений нет"), SF_CX, SF_CY + 14, 36, SFC_DIM, SFT_NONE);
  }
}
// the items as elements: their masks (made now if new), their keys, their middles
static int sf_elements(SfRun &M, const FaceLayer &L, const SfBuild &b, SfEl *out) {
  int n = 0;
  for (int k = 0; k < b.n && n < SF_ELS; k++) {
    const SfItem &it = b.it[k];
    // Focus 2.0: a word or a number is its letters, each an element of its own (gkey — the word's, Dot flow's group);
    // their masks — each letter's, at the word's size (the same pen as the word's: no kerning in our fonts)
    if (M.look == SFL_FOCUS2 && it.font != 3 && it.s && it.s[0]) {
      const char *q = it.s;
      halo_utf8_next(q);
      if (*q) {
        const uint32_t pkey = sf_fnv(sf_fnv(sf_fnv(sf_item_mask_key(it), (uint32_t)(int32_t)it.x), (uint32_t)(int32_t)it.y), it.slot);
        const HaloFont *f = sf_font(L, it.font);
        const char *p = it.s;
        float pen = it.x;
        uint32_t gi = 0;
        while (*p && n < SF_ELS) {
          const uint32_t c = halo_utf8_next(p);
          SfItem g = it;
          g.s = nullptr, g.code = c, g.x = pen;
          pen += sf_adv(f, c, it.em);
          if (c == ' ' || c == 0xA0) continue;
          SfMask *m = sf_mask_get(M, L, g);
          if (!m) continue;
          SfEl &e = out[n++];
          e.m = m, e.slot = it.slot, e.col = it.col, e.a = it.a, e.pill = false, e.em = it.em;
          e.cx = g.x + m->ox + m->iw * 0.5f, e.cy = it.y + m->oy + m->ih * 0.5f;
          e.gkey = pkey, e.key = sf_fnv(sf_fnv(pkey, gi++), c);
        }
        continue;
      }
    }
    SfMask *m = sf_mask_get(M, L, it);
    if (!m) continue;
    SfEl &e = out[n++];
    e.m = m, e.slot = it.slot, e.col = it.col, e.a = it.a, e.pill = it.font == 3, e.em = it.font == 3 ? 34 : it.em;
    e.cx = it.x + m->ox + m->iw * 0.5f, e.cy = it.y + m->oy + m->ih * 0.5f;
    e.key = sf_fnv(sf_fnv(sf_fnv(m->key, (uint32_t)(int32_t)it.x), (uint32_t)(int32_t)it.y), it.slot);
    e.gkey = e.key;
  }
  return n;
}

// ================= The pieces =================
struct SfLookK { float fade[4], stretch, b0, b1, dur, m0, m1, m2; };  // its fades, its stretch, blur b0 + b1 × size, ×time, melt
static const SfLookK SF_K[2] = {
    {{0.2f, 0.62f, 0.26f, 0.7f}, 0.85f, 2.5f, 0.12f, 1.3f, 0.22f, 0.3f, 1.0f},   // Liquid
    {{0.1f, 0.6f, 0.3f, 0.78f}, 0.5f, 3.0f, 0.09f, 1.15f, 0.25f, 0.3f, 0.8f}};    // Focus (the old and the new soft
                                                                                   // pictures overlap 0.3–0.6: a gap
                                                                                   // between them went black)
static const float SF_TW[3] = {7, 9.5f, 13}, SF_TDUR[3] = {0.82f, 0.6f, 0.44f};  // the tempo: ω, the fades' time
static inline float sf_bump(float u) { return u <= 0 || u >= 1 ? 0 : sinf(HALO_PI * u); }
// how melted a piece is on its way: fast in, slow out (the new element shows through as it sets)
static float sf_melt(const SfRun &M, const SfPiece &c) {
  if (c.tau >= 1) return 0;
  const SfLookK &K = SF_K[M.look == SFL_LIQUID ? 0 : 1];
  const float u = c.tau, carry = c.melt0 * (1 - sf_smooth(0, 0.5f, u));
  const float m = c.dying ? sf_smooth(0, 0.35f, u) * (1 - sf_smooth(0.85f, 1, u)) : sf_smooth(0, K.m0, u) * (1 - sf_smooth(K.m1, K.m2, u));
  return carry > m ? carry : m;
}
// How much of a layer is its sharp self (its mask as it is, at its own place at rest — never moved a pixel at a time):
// a leaving one goes soft over the first 14 % of the flight (from what it had), an arriving one comes in from 68 % to the
// end, a steady one — all of it
static inline float sf_share(const SfRun &M, const SfPiece &c, const SfLayer &l) {
  const bool focus = sf_focusish(M.look);  // (Focus: sharp by 93 % — the last frames are its sharp self alone)
  if (l.dir < 0) return c.tau >= 1 ? 0 : l.sh0 * (1 - sf_smooth(0, 0.14f, c.tau));
  if (l.dir > 0) return c.dying ? 0 : c.tau >= 1 ? 1 : focus ? sf_smooth(0.6f, 0.93f, c.tau) : sf_smooth(0.68f, 1, c.tau);
  return 1;
}
static bool sf_settled(const SfPiece &c) {
  return c.tau >= 1 && c.delay <= 0 && c.hold <= 0 && c.vx == 0 && c.vy == 0 && c.vw == 0 && c.vh == 0;
}
static int sf_free_piece(SfRun &M) {
  for (int c = 0; c < SF_PIECES; c++) if (!M.pc[c].used) return c;
  int best = -1;  // (none free: the dying one furthest on goes)
  for (int c = 0; c < SF_PIECES; c++) if (M.pc[c].dying && (best < 0 || M.pc[c].tau > M.pc[best].tau)) best = c;
  return best;
}
static float sf_delay(const SfPiece &c, const SfOpt &o) {
  if (fabsf(c.vx) + fabsf(c.vy) > 25) return 0;  // (already moving: it turns at once)
  if (o.dir) return 0.12f * sf_c01(o.dir > 0 ? (o.atx - c.x + 60) / SF_W : (c.x - o.atx + 60) / SF_W);  // (the finger's way)
  const float dx = c.x - o.atx, dy = c.y - o.aty;
  return 0.1f * sf_c01(halo_sqrt(dx * dx + dy * dy) / 420);  // (rings out of the touch)
}
static inline float sf_rnd(SfRun &M) { M.rng ^= M.rng << 13, M.rng ^= M.rng >> 17, M.rng ^= M.rng << 5; return (M.rng >> 8) * (1.0f / 16777216.0f); }
static inline float sf_kt(const SfRun &M) { return SF_TW[M.tempo] * (1 / 9.5f); }  // (the tempo: × the normal's speed)
static void sf_kick(SfRun &M, SfPiece &c, const SfOpt &o) {
  if (M.look == SFL_FOCUS2) {  // Dot flow's swarm: a push towards its place and a curl to the side, each its own
    const bool moving = fabsf(c.vx) + fabsf(c.vy) > 25;  // (already moving: it turns at once)
    const float kt = sf_kt(M), w = 14 * kt, dx = c.tx - c.x, dy = c.ty - c.y, dd = dx * dx + dy * dy;
    const float id = dd > 1 ? sf_rsqrt(dd) : 1, d = dd > 1 ? dd * id : 1;
    const float cc = (sf_rnd(M) - 0.5f) * 2 * 8 * (d * 0.7f < 150 ? d * 0.7f : 150) * 2 * kt, v0 = 0.41f * 1.5f * w;
    c.vx += -dy * id * cc + dx * v0, c.vy += dx * id * cc + dy * v0;
    // (its own delay holds only its moving: its clock runs from the swipe — every letter goes soft at once, as Focus's
    // pieces do; one waiting sharp among blurred ones looked like a hole in the text)
    c.hold = moving ? 0 : sf_rnd(M) * 0.19f / kt;
    c.delay = 0;
    return;
  }
  if (o.dir) c.vx += -o.dir * 170;
  else if (o.vert) c.vy += o.vert * 120;
}
static void sf_morph(SfRun &M, SfPiece &c, const SfEl &e, const SfOpt &o, bool fresh) {
  c.melt0 = fresh ? 1 : sf_melt(M, c);
  int n = 0;
  for (int k = 0; k < c.nl; k++) {
    SfLayer l = c.l[k];
    l.sh0 = sf_share(M, c, l), l.a0 = l.a, l.dir = -1;
    if (l.a0 > 0.003f) c.l[n++] = l;
  }
  while (n >= SF_LAYERS) {  // (no room: the faintest goes)
    int w = 0;
    for (int k = 1; k < n; k++) if (c.l[k].a0 < c.l[w].a0) w = k;
    c.l[w] = c.l[--n];
  }
  c.l[n++] = {e, 0, 0, 1, 0};
  c.nl = n;
  c.main = e, c.tx = e.cx, c.ty = e.cy, c.tw = e.m->iw, c.th = e.m->ih, c.tau = 0, c.delay = sf_delay(c, o), c.durk = 0;
  sf_kick(M, c, o);
}
static void sf_retire(SfRun &M, SfPiece &c, float x, float y, float w, float h, const SfOpt &o) {
  c.melt0 = sf_melt(M, c);
  for (int k = 0; k < c.nl; k++) c.l[k].sh0 = sf_share(M, c, c.l[k]), c.l[k].a0 = c.l[k].a, c.l[k].dir = -1;
  c.dying = true, c.tx = x, c.ty = y, c.tw = w, c.th = h, c.tau = 0, c.delay = sf_delay(c, o);
  sf_kick(M, c, o);
}
static inline float sf_size_cost(float w, float h, const SfEl &e) {
  return 40 * fabsf(logf((w * h + 50) / (e.m->iw * (float)e.m->ih + 50)));
}
// A new screen: element to element
static void sf_apply(SfRun &M, const SfEl *els, int n, const SfOpt &o) {
  SfApplyTmp &A = M.at_;
  bool *fc = A.fc, *fe = A.fe, *leave = A.leave;
  int *live = A.live, *pc_ = A.pc_, *pe_ = A.pe_, nl = 0;
  float *px = A.px, *py = A.py, *pw = A.pw, *ph = A.ph, *pvx = A.pvx, *pvy = A.pvy;
  for (int c = 0; c < SF_PIECES; c++) {
    fc[c] = M.pc[c].used && !M.pc[c].dying;
    if (fc[c]) live[nl++] = c;
  }
  for (int k = 0; k < n; k++) fe[k] = true;
  int np = 0;
  for (int k = 0; k < n; k++)  // the same element: it stays (an interrupted flight to it carries on)
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (fc[c] && M.pc[c].main.key == els[k].key) { fc[c] = fe[k] = false; M.pc[c].main = els[k]; break; }
    }
  for (int k = 0; k < n; k++) {  // the same slot: it changes in place (a clock digit into its digit)
    if (!fe[k]) continue;
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (fc[c] && M.pc[c].main.slot == els[k].slot) { fc[c] = fe[k] = false, pc_[np] = c, pe_[np++] = k; break; }
    }
  }
  for (;;) {  // the nearest ones, one to one
    float best = 1e9f;
    int bc = -1, be = -1;
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (!fc[c]) continue;
      const SfPiece &P = M.pc[c];
      for (int k = 0; k < n; k++) {
        if (!fe[k]) continue;
        const float dx = P.x - els[k].cx, dy = P.y - els[k].cy, d = halo_sqrt(dx * dx + dy * dy) + sf_size_cost(P.w, P.h, els[k]);
        if (d < best) best = d, bc = c, be = k;
      }
    }
    if (bc < 0) break;
    fc[bc] = fe[be] = false, pc_[np] = bc, pe_[np++] = be;
  }
  for (int q = 0; q < nl; q++) {  // (where they were before any turns)
    const SfPiece &P = M.pc[live[q]];
    px[q] = P.x, py[q] = P.y, pw[q] = P.w, ph[q] = P.h, pvx[q] = P.vx, pvy[q] = P.vy;
  }
  for (int c = 0; c < SF_PIECES; c++) leave[c] = fc[c];
  for (int k = 0; k < np; k++) sf_morph(M, M.pc[pc_[k]], els[pe_[k]], o, false);
  for (int k = 0; k < n; k++) {  // a new one with no pair: out of the nearest piece (or out of nothing where it stands)
    if (!fe[k]) continue;
    const SfEl &e = els[k];
    int src = -1;
    float bd = 1e9f;
    if (!o.inplace)
      for (int q = 0; q < nl; q++) {
        const float dx = px[q] - e.cx, dy = py[q] - e.cy, d = dx * dx + dy * dy;
        if (d < bd) bd = d, src = q;
      }
    const int c = sf_free_piece(M);
    if (c < 0) continue;
    SfPiece &P = M.pc[c];
    memset(&P, 0, sizeof P);  // (no temporary piece on the stack)
    P.used = true;
    if (src >= 0) P.x = px[src], P.y = py[src], P.w = pw[src], P.h = ph[src], P.vx = pvx[src], P.vy = pvy[src];
    else P.x = e.cx, P.y = e.cy, P.w = e.m->iw * 0.6f, P.h = e.m->ih * 0.6f;
    P.bb[2] = P.pbb[2] = -1, P.lx = P.x, P.ly = P.y;  // (shift trace: no jump from 0, 0)
    sf_morph(M, P, e, o, true);
  }
  for (int c = 0; c < SF_PIECES; c++) {  // a piece with no pair: into the nearest new element (in place — where it is)
    if (!leave[c]) continue;
    SfPiece &P = M.pc[c];
    int t = -1;
    float bd = 1e9f;
    if (!o.inplace)
      for (int k = 0; k < n; k++) {
        const float dx = P.x - els[k].cx, dy = P.y - els[k].cy, d = dx * dx + dy * dy;
        if (d < bd) bd = d, t = k;
      }
    if (t >= 0) sf_retire(M, P, els[t].cx, els[t].cy, fminf(P.w, els[t].m->iw) * 0.45f, fminf(P.h, els[t].m->ih) * 0.45f, o);
    else sf_retire(M, P, P.x, P.y, P.w * 0.6f, P.h * 0.6f, o);
  }
}
// Focus 2.0's pairing — Dot flow's (fw_apply, fw_elems, fw_rank) on letters instead of dots: a letter kept stays; a
// changed element's letters go to the new one of its slot, in order of x + 0.04 y (a clock digit into its digit, a line
// into a line); the rest word to word — each old word's letters to the nearest new word (their middles), in order; too
// many — the rest flow into their neighbours; too few — out of their neighbours (none — out of the nearest piece of all;
// in place — out of nothing). Then each its own delay and curl (sf_kick), Focus's clock, blur and sharp end
static void sf_rank_sort(int *idx, float *key, int n) {  // (a few dozen: insertion)
  for (int i = 1; i < n; i++) {
    const int v = idx[i];
    const float k = key[i];
    int j = i - 1;
    for (; j >= 0 && key[j] > k; j--) idx[j + 1] = idx[j], key[j + 1] = key[j];
    idx[j + 1] = v, key[j + 1] = k;
  }
}
static void sf_apply2(SfRun &M, const SfEl *els, int n, const SfOpt &o) {
  SfApplyTmp &A = M.at_;
  bool *fc = A.fc, *fe = A.fe;
  int *live = A.live, nl = 0, np = 0, ng = 0, nr = 0;
  float *px = A.px, *py = A.py, *pw = A.pw, *ph = A.ph, *pvx = A.pvx, *pvy = A.pvy;
  for (int c = 0; c < SF_PIECES; c++) {
    fc[c] = M.pc[c].used && !M.pc[c].dying;
    if (fc[c]) live[nl++] = c;
  }
  for (int k = 0; k < n; k++) fe[k] = true;
  for (int k = 0; k < n; k++)  // the same letter: it stays (a flight to it carries on)
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (fc[c] && M.pc[c].main.key == els[k].key) { fc[c] = fe[k] = false; M.pc[c].main = els[k]; break; }
    }
  // in one order the i-th to the i-th (fw_rank): cl/ck — m pieces, el/ek — n letters
  auto rank = [&](int m, int nn) {
    sf_rank_sort(A.cl, A.ck, m), sf_rank_sort(A.el, A.ek, nn);
    if (!nn) { for (int j = 0; j < m; j++) A.rC[nr] = A.cl[j], A.rE[nr++] = -1; return; }
    if (!m) { for (int i = 0; i < nn; i++) A.gE[ng] = A.el[i], A.gS[ng++] = -1; return; }
    if (m >= nn) {
      int last = -1;
      for (int i = 0; i < nn; i++) {
        const int j = (int)((i + 0.5f) * m / nn);
        for (int jj = last + 1; jj < j; jj++) A.rC[nr] = A.cl[jj], A.rE[nr++] = A.el[(int)((float)jj * nn / m)];  // (between: into a neighbour)
        A.pc_[np] = A.cl[j], A.pe_[np++] = A.el[i], last = j;
      }
      for (int jj = last + 1; jj < m; jj++) A.rC[nr] = A.cl[jj], A.rE[nr++] = A.el[nn - 1];
    } else {
      int last = -1;
      for (int j = 0; j < m; j++) {
        const int i = (int)((j + 0.5f) * nn / m);
        for (int ii = last + 1; ii < i; ii++) A.gE[ng] = A.el[ii], A.gS[ng++] = A.cl[(int)((float)ii * m / nn)];  // (out of a neighbour)
        A.pc_[np] = A.cl[j], A.pe_[np++] = A.el[i], last = i;
      }
      for (int ii = last + 1; ii < nn; ii++) A.gE[ng] = A.el[ii], A.gS[ng++] = A.cl[m - 1];
    }
  };
  for (int k = 0; k < n; k++) {  // a slot to its slot
    if (!fe[k]) continue;
    const uint8_t sl = els[k].slot;
    int m = 0, nn = 0;
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (fc[c] && M.pc[c].main.slot == sl) A.cl[m] = c, A.ck[m++] = M.pc[c].x + 0.04f * M.pc[c].y, fc[c] = false;
    }
    if (!m) continue;
    for (int k2 = k; k2 < n; k2++)
      if (fe[k2] && els[k2].slot == sl) A.el[nn] = k2, A.ek[nn++] = els[k2].cx + 0.04f * els[k2].cy, fe[k2] = false;
    rank(m, nn);
  }
  int nfree = 0;
  for (int q = 0; q < nl; q++) nfree += fc[live[q]];
  if (o.inplace || !nfree) {
    for (int k = 0; k < n; k++) if (fe[k]) A.gE[ng] = k, A.gS[ng++] = -1;
    for (int q = 0; q < nl; q++) if (fc[live[q]]) A.rC[nr] = live[q], A.rE[nr++] = -1;
  } else {  // word to word: the new words (their middles), the old ones — each to the nearest new
    int nw = 0, ow = 0;
    for (int k = 0; k < n; k++) {
      if (!fe[k]) continue;
      int w = 0;
      while (w < nw && A.ngk[w] != els[k].gkey) w++;
      if (w == nw) A.ngk[nw] = els[k].gkey, A.ngx[nw] = A.ngy[nw] = 0, A.ngn[nw++] = 0;
      A.ngx[w] += els[k].cx, A.ngy[w] += els[k].cy, A.ngn[w]++, A.eg[k] = w;
    }
    for (int q = 0; q < nl; q++) {
      const int c = live[q];
      if (!fc[c]) continue;
      int w = 0;
      while (w < ow && A.ogk[w] != M.pc[c].main.gkey) w++;
      if (w == ow) A.ogk[ow] = M.pc[c].main.gkey, A.ogx[ow] = A.ogy[ow] = 0, A.ogn[ow++] = 0;
      A.ogx[w] += M.pc[c].x, A.ogy[w] += M.pc[c].y, A.ogn[w]++, A.cg[c] = w;
    }
    for (int w = 0; w < nw; w++) A.ngx[w] /= A.ngn[w], A.ngy[w] /= A.ngn[w];
    for (int w = 0; w < ow; w++) {
      const float x = A.ogx[w] / A.ogn[w], y = A.ogy[w] / A.ogn[w];
      float bd = 1e30f;
      A.ogto[w] = 0;
      for (int v = 0; v < nw; v++) {
        const float d = (A.ngx[v] - x) * (A.ngx[v] - x) + (A.ngy[v] - y) * (A.ngy[v] - y);
        if (d < bd) bd = d, A.ogto[w] = v;
      }
    }
    for (int v = 0; v < nw; v++) {
      int m = 0, nn = 0;
      for (int q = 0; q < nl; q++) {
        const int c = live[q];
        if (fc[c] && A.ogto[A.cg[c]] == v) A.cl[m] = c, A.ck[m++] = M.pc[c].x + 0.04f * M.pc[c].y;
      }
      for (int k = 0; k < n; k++) if (fe[k] && A.eg[k] == v) A.el[nn] = k, A.ek[nn++] = els[k].cx + 0.04f * els[k].cy;
      rank(m, nn);
    }
  }
  for (int q = 0; q < nl; q++) {  // (where they were before any turns)
    const SfPiece &P = M.pc[live[q]];
    px[q] = P.x, py[q] = P.y, pw[q] = P.w, ph[q] = P.h, pvx[q] = P.vx, pvy[q] = P.vy;
  }
  auto qof = [&](int c) { for (int q = 0; q < nl; q++) if (live[q] == c) return q; return -1; };
  for (int k = 0; k < np; k++) sf_morph(M, M.pc[A.pc_[k]], els[A.pe_[k]], o, false);
  for (int g = 0; g < ng; g++) {  // a new letter out of a neighbour (none — out of the nearest piece of all; in place — of nothing)
    const SfEl &e = els[A.gE[g]];
    int src = A.gS[g] >= 0 ? qof(A.gS[g]) : -1;
    if (src < 0 && !o.inplace) {
      float bd = 1e9f;
      for (int q = 0; q < nl; q++) {
        const float dx = px[q] - e.cx, dy = py[q] - e.cy, d = dx * dx + dy * dy;
        if (d < bd) bd = d, src = q;
      }
    }
    const int c = sf_free_piece(M);
    if (c < 0) continue;
    SfPiece &P = M.pc[c];
    memset(&P, 0, sizeof P);
    P.used = true;
    if (src >= 0) P.x = px[src], P.y = py[src], P.w = pw[src], P.h = ph[src], P.vx = pvx[src], P.vy = pvy[src];
    else P.x = e.cx, P.y = e.cy, P.w = e.m->iw * 0.6f, P.h = e.m->ih * 0.6f;
    P.bb[2] = P.pbb[2] = -1, P.lx = P.x, P.ly = P.y;
    sf_morph(M, P, e, o, true);
  }
  for (int r = 0; r < nr; r++) {  // a letter with nowhere to go: into its neighbour (in place — it melts where it is)
    SfPiece &P = M.pc[A.rC[r]];
    if (A.rE[r] >= 0) {
      const SfEl &e = els[A.rE[r]];
      sf_retire(M, P, e.cx, e.cy, fminf(P.w, e.m->iw) * 0.45f, fminf(P.h, e.m->ih) * 0.45f, o);
    } else sf_retire(M, P, P.x, P.y, P.w * 0.6f, P.h * 0.6f, o);
  }
}
static const float SF_GHOST_FADE[4] = {0.55f, 0.92f, 0, 1};  // (the light: whole on its way, gone into the bell)
static void sf_bell_ring(SfRun &M);
static void sf_step(SfRun &M, SfPiece &c, float dt) {
  if (c.delay > 0) {
    c.delay -= dt;
    if (c.delay > 0) return;
  }
  bool hold = false;  // (Focus 2.0: its own delay — it waits to move; its clock runs)
  if (c.hold > 0) c.hold -= dt, hold = c.hold > 0;
  const float w = SF_TW[M.tempo], *f = c.ghost ? SF_GHOST_FADE : SF_K[M.look == SFL_LIQUID ? 0 : 1].fade;
  int n = c.ghost || hold ? 0 : (int)(dt / 0.006f) + 1;  // (a ghost flies its curve, no springs)
  const float h = dt / (n ? n : 1);
  const bool f2 = M.look == SFL_FOCUS2;  // (Focus 2.0: Dot flow's spring — ω 14, ζ 1.1; past its place on an axis it stops)
  const float wf = 14 * sf_kt(M), k2 = f2 ? wf * wf : w * w, d2 = f2 ? 2 * 1.103f * wf : 2 * w;
  while (n--) {
    const float ex = c.tx - c.x, ey = c.ty - c.y;
    c.vx += (k2 * ex - d2 * c.vx) * h, c.x += c.vx * h;
    c.vy += (k2 * ey - d2 * c.vy) * h, c.y += c.vy * h;
    if (f2) {
      if ((ex > 0 && c.x > c.tx) || (ex < 0 && c.x < c.tx)) c.x = c.tx, c.vx = 0;
      if ((ey > 0 && c.y > c.ty) || (ey < 0 && c.y < c.ty)) c.y = c.ty, c.vy = 0;
    }
    c.vw += (w * w * (c.tw - c.w) - 2 * w * c.vw) * h, c.w += c.vw * h;
    c.vh += (w * w * (c.th - c.h) - 2 * w * c.vh) * h, c.h += c.vh * h;
  }
  if (c.tau < 1) {
    const float t0 = c.tau;
    c.tau += dt / (SF_TDUR[M.tempo] * SF_K[M.look == SFL_LIQUID ? 0 : 1].dur * (c.durk > 0 ? c.durk : 1));
    if (c.tau > 1) c.tau = 1;
    // The flight ends on its clock: what the spring still has to go is taken in from 40 % of the flight on, all of it by
    // 85 % — the piece arrives as its picture sharpens and stops there (the spring's long tail used to creep on after the
    // picture was done, then the last pixel or so was snapped in — every piece at once: a nudge of the whole screen)
    const float r0 = 1 - sf_smooth(0.4f, 0.85f, t0), r1 = 1 - sf_smooth(0.4f, 0.85f, c.tau);
    if (c.ghost) {  // its curve: off at the finger's speed, still at its end — in by 85 % of the flight
      const float *P = c.path, x = c.tau < 0.85f ? c.tau / 0.85f : 1, e = 1 - x, s = 1 - e * e * e;
      const float a = (1 - s) * (1 - s), b = 2 * s * (1 - s), q = s * s;
      c.x = a * P[0] + b * P[2] + q * P[4], c.y = a * P[1] + b * P[3] + q * P[5];
      c.w = P[6] + (c.tw - P[6]) * s, c.h = P[7] + (c.th - P[7]) * s;
      if (t0 < 0.6f && c.tau >= 0.6f) sf_bell_ring(M);
    } else if (r1 < r0) {
      const float k = r0 > 1e-5f ? r1 / r0 : 0;
      c.x = c.tx - (c.tx - c.x) * k, c.y = c.ty - (c.ty - c.y) * k, c.w = c.tw - (c.tw - c.w) * k, c.h = c.th - (c.th - c.h) * k;
      c.vx *= k, c.vy *= k, c.vw *= k, c.vh *= k;
    }
    for (int k = 0; k < c.nl; k++) {
      SfLayer &l = c.l[k];
      l.a = l.dir < 0 ? l.a0 * (1 - sf_smooth(f[0], f[1], c.tau)) : l.dir > 0 ? l.a0 + (1 - l.a0) * sf_smooth(f[2], f[3], c.tau) : 1;
    }
    if (c.tau >= 1) {
      int n2 = 0;
      for (int k = 0; k < c.nl; k++) if (c.l[k].dir > 0) c.l[n2] = c.l[k], c.l[n2].dir = 0, c.l[n2].a = 1, n2++;
      c.nl = n2;
    }
  }
  const float err = fabsf(c.tx - c.x) + fabsf(c.ty - c.y) + fabsf(c.tw - c.w) + fabsf(c.th - c.h);
  if (err < 0.08f && fabsf(c.vx) + fabsf(c.vy) + fabsf(c.vw) + fabsf(c.vh) < 1)
    c.x = c.tx, c.y = c.ty, c.w = c.tw, c.h = c.th, c.vx = c.vy = c.vw = c.vh = 0;
}
static void sf_land(SfPiece &c) {  // (Always On: time stands still — every flight ends at once)
  c.x = c.tx, c.y = c.ty, c.w = c.tw, c.h = c.th, c.vx = c.vy = c.vw = c.vh = 0, c.delay = 0, c.tau = 1;
  int n = 0;
  for (int k = 0; k < c.nl; k++) if (c.l[k].dir > 0 || c.l[k].dir == 0) c.l[n] = c.l[k], c.l[n].dir = 0, c.l[n].a = 1, n++;
  c.nl = n;
  if (c.dying) c.used = false;
}

// ================= Glow and Landing: the screen rebuilt by carriers, Dot flow's way =================
// The stand "Focus + Dot flow" (web/mockups/watch206-focusflow.html, 28 Nov 2026): the user kept two of its ways to try
// on the board —
//   Glow     Focus at rest and at both ends; in flight each element is a cloud of soft spots of light sampled from its
//            own ink, flown Dot flow's way and added into Focus's soft grid (the 4 px one): a haze that gathers
//   Landing  Dot flow's dots in flight (its sampling, its swarm), Focus's sharp elements at rest
// Who goes where (flow.h, "word to word"): an element kept keeps its carriers (a flight to it carries on); a changed one
// gives them to the new one of its slot (a clock digit into its digit); the rest — each old element's carriers to the
// nearest new element (their middles), inside by order of x + 0.04 y; too many — the rest fly towards their neighbours
// and fade; too few — out of their neighbours. How they fly — the user's Dot flow (27 Nov): Swarm at speed 200 % (ω 14),
// start 41 (a push towards the place), end 69 (ζ 1.1), each its own delay (up to 0.19 s) and a curl to the side; and, as
// Focus, on their own clock (0.62 s): the spring's remainder taken in from 40 to 85 % of it — no tail, no snap. What is
// sharp follows the element's clock (sf_share's): an old one goes soft over the first 14 %, a new one comes in from 60 to
// 93 %; a carrier shows only as much as neither of its elements is sharp — at rest none is drawn. The tempo scales it all
#define SK_MAX 3600  // carriers (Landing: a screen ~1400 dots; a change has the old ones and the new)
#define SK_G 48      // elements: a screen's (≤ SF_ITEMS) and the ones still leaving
#define SK_PL 2400   // places an element at most (the sampling's scratch)
#define SK_NK 12     // Landing's stamps: radii 0.7 .. 2.9 px (Dot flow's)
static uint8_t sk_g8[64];  // (Glow's spots: e^−t, t = 0 .. 3.2 in 64 steps, 0..255)
static void sk_lut_init() { for (int k = 0; k < 64; k++) sk_g8[k] = (uint8_t)(255 * expf(-k * 0.05f) + 0.5f); }
struct SkPl { float x, y, r, a, w; SfC c; };  // a place: where, a dot's radius, its light, a spot's ink (px²), its colour
struct SkG {          // an element with its places
  SfEl el;
  bool used, live;    // live — on the screen now; else leaving
  int8_t dir;         // +1 coming in, 0 here, −1 leaving
  float t0, sh0, sh;  // its clock's start; how sharp it was when it began to leave; how sharp it is this frame
  float S, ws, wr;    // coming in: how sharp by its carriers' way (only grows); their ways at set-off and left (sums)
  int wn;
  SkPl *pl;
  int16_t *who;       // each place's carrier (−1 none)
  int n;
  float cx, cy;       // its places' middle
  float bb[4], pb[4]; // what changed of it on screen: this frame, the last one (damage)
};
struct SkP {          // a carrier: a dot (Landing) or a soft spot of light (Glow)
  float x, y, vx, vy, a, r, w;
  float tx, ty, ta, tr, tw;  // where it goes and what it is there
  float tau, t0, melt0, curl, ga;
  float d0;           // its way, px, when it set off (its element sharpens by how much of the way is left)
  SfC c, c0, tc;
  uint8_t used, fl, leave, ghost, inplace;  // fl: 0 still on its place, 1 waiting (t0), 2 flying
  int8_t gdir, src, dest;   // the swipe's way (a ghost's); the elements it shows (−1 none)
  int16_t from;             // the carrier it comes out of (−1 — out of nothing)
};
struct SkDot { int16_t x4, y4; uint8_t k, a, r, g, b; };  // Landing: a dot as drawn — its middle in ¼ px, stamp, light, RGB
struct SkSpot { float X, Y, inv, amp; int16_t x0, y0, x1, y1; uint8_t r5, g6, b5, m8, wide; };  // Glow: a spot as drawn (wide —
// σ ≥ 4.5 px: into the 8 px grid)
struct SkStampRow { int8_t dr, c0; uint8_t n; uint8_t lv[11]; };
struct SkStamp { uint8_t nr; SkStampRow row[11]; };
struct SkRun {
  SkP *p;
  int16_t *freel;
  int nfree, hi;
  uint32_t rng;
  SkG g[SK_G];
  float kt, k2, d2, v0, idc, ide, de, dmax;  // the tempo's: × speed, ω², damping, the start's push, 1 / a flight, 1 / an element's clock …
  float grain;
  int step;           // Glow: a spot a step × step cell (by the grain)
  float ring_at;      // the light of a deleted one gets to the bell then: it rings
  bool gh;            // (sk_apply: this change is a delete — the icon's carriers fly into the bell)
  uint8_t dslot;      // (sk_apply: this slot waits dval s — the count waits for the light)
  float dval;
  // the matching's scratch (PSRAM)
  SkPl *tmp;
  int16_t *vi, *ti, *rel, *all, *gho;
  int8_t *relg, *allg;
  uint8_t *rels, *relu, *mark, *u8;
  float *key, *pkey, *ax, *ay;  // (sorting keys; the free carriers' places side by side — the nearest-of-all search)
  struct SkKey { float k; int16_t i; } *pairs;  // (a sort: keys beside their indices — no reads at random in PSRAM)
  uint8_t *mf;        // internal RAM, each carrier: 0 free, 1 + fl (1 still, 2 waiting, 3 flying) — a frame skips the still
  int8_t *ms, *md;    // ones no one sees without reading them; their elements (src, dest)
  int16_t (*rb)[4];   // internal RAM: each record's box on screen (the bands' and pieces' tests)
  int nfly_last;
  int8_t newof[SF_ITEMS], nw[SF_ITEMS], restg[SF_ITEMS], ogto[SK_G];
  float ogx[SK_G], ogy[SK_G];
  int ogn[SK_G];
  // as drawn
  void *rec;          // SkDot (Landing) or SkSpot (Glow): nrec of them
  int nrec;
  int16_t *band[2];   // (each core: the spots of the band it draws)
  SkStamp *stamps;
  float cbb[4], cpb[4];  // (carriers of no element: a box of their own)
  // shift stat
  uint32_t us_frame, us_frame_max, us_apply_max, n_frames, fly_max, rec_max;
  int nfly_now;       // (shift trace: flying this frame)
  uint32_t us_now, us_apply_now;
  uint32_t us_sample, us_free;    // (shift stat: sampling new elements' places; elements let go — since the last stat)  // (shift trace: this frame's step + records µs; a screen's matching done this frame)
};
static inline float sk_rnd(SkRun &K) { K.rng ^= K.rng << 13, K.rng ^= K.rng >> 17, K.rng ^= K.rng << 5; return (K.rng >> 8) * (1.0f / 16777216.0f); }
static inline void sk_empty(float *b) { b[0] = b[1] = 1e9f, b[2] = b[3] = -1e9f; }
static inline void sk_grow(float *b, float x0, float y0, float x1, float y1) {
  b[0] = x0 < b[0] ? x0 : b[0], b[1] = y0 < b[1] ? y0 : b[1], b[2] = x1 > b[2] ? x1 : b[2], b[3] = y1 > b[3] ? y1 : b[3];
}
static void sk_tempo(SkRun &K, int tempo) {
  static const float KT[3] = {0.78f, 1, 1.3f};
  K.kt = KT[tempo < 0 ? 0 : tempo > 2 ? 2 : tempo];
  const float w = 14 * K.kt;  // (Dot flow: ω = 7 × speed 2; ζ = 2 − 1.3 × end 0.69; the push 0.41 × 1.5 × ω)
  K.k2 = w * w, K.d2 = 2 * (2 - 1.3f * 0.69f) * w, K.v0 = 0.41f * 1.5f * w;
  const float dc = 0.62f / K.kt;
  K.dmax = 0.19f / K.kt, K.de = dc + K.dmax, K.idc = 1 / dc, K.ide = 1 / K.de;
}
static void sk_grain(SkRun &K, float g) { K.grain = sf_c01(g), K.step = (int)(8 - 4 * K.grain + 0.5f); }
static void sk_stamps(SkRun &K) {  // (flow.h's fw_stamps: a disc of radius r, 4 × 4 places inside a pixel)
  for (int k = 0; k < SK_NK; k++) {
    const float r = 0.7f + 0.2f * k;
    const int reach = (int)(r + 1.5f);
    for (int fy = 0; fy < 4; fy++)
      for (int fx = 0; fx < 4; fx++) {
        SkStamp &s = K.stamps[(k * 4 + fy) * 4 + fx];
        s.nr = 0;
        const float cx = (fx + 0.5f) / 4, cy = (fy + 0.5f) / 4;
        for (int dr = -reach; dr <= reach && s.nr < 11; dr++) {
          int lv[11], c0 = 99, c1 = -99;
          for (int dc = -reach; dc <= reach; dc++) {
            const float d = sqrtf((dc + 0.5f - cx) * (dc + 0.5f - cx) + (dr + 0.5f - cy) * (dr + 0.5f - cy)), cov = r + 0.5f - d;
            const int l = cov >= 1 ? 255 : cov <= 0 ? 0 : (int)(cov * 255 + 0.5f);
            lv[dc + reach] = l;
            if (l) c0 = c0 < dc ? c0 : dc, c1 = c1 > dc ? c1 : dc;
          }
          if (c1 < c0) continue;
          SkStampRow &w = s.row[s.nr++];
          w.dr = (int8_t)dr, w.c0 = (int8_t)c0, w.n = (uint8_t)(c1 - c0 + 1);
          for (int j = 0; j < w.n; j++) w.lv[j] = (uint8_t)lv[c0 + j + reach];
        }
      }
  }
}
static void sk_free(SkRun *K) {
  if (!K) return;
  for (int g = 0; g < SK_G; g++) free(K->g[g].pl), free(K->g[g].who);
  free(K->p), free(K->freel), free(K->tmp), free(K->vi), free(K->relg), free(K->key), free(K->rec), free(K->stamps);
  free(K->pairs), free(K->mf), free(K->rb);
  free(K);
}
static void sk_pool(SkRun &K) {  // (every carrier free)
  for (int k = 0; k < SK_MAX; k++) K.freel[k] = (int16_t)(SK_MAX - 1 - k), K.p[k].used = 0, K.mf[k] = 0;
  K.nfree = SK_MAX, K.hi = 0;
}
static SkRun *sk_get(SfRun &M) {
  if (M.sk) return M.sk;
  const uint32_t ps = MALLOC_CAP_SPIRAM;
  SkRun *K = (SkRun *)heap_caps_calloc(1, sizeof(SkRun), ps);
  if (!K) return nullptr;
  K->p = (SkP *)heap_caps_calloc(SK_MAX, sizeof(SkP), ps);
  K->freel = (int16_t *)heap_caps_malloc(SK_MAX * sizeof(int16_t), ps);
  K->tmp = (SkPl *)heap_caps_malloc(SK_PL * sizeof(SkPl), ps);
  K->vi = (int16_t *)heap_caps_malloc(SK_MAX * sizeof(int16_t) * 7, ps);  // vi, ti, rel, all, gho, the two bands' lists
  K->relg = (int8_t *)heap_caps_malloc(SK_MAX * 6, ps);                   // relg, allg, rels, relu, mark, u8
  K->key = (float *)heap_caps_malloc(SK_MAX * sizeof(float) * 4, ps);     // key, pkey, ax, ay
  K->rec = heap_caps_malloc(SK_MAX * sizeof(SkSpot), ps);
  K->stamps = (SkStamp *)heap_caps_malloc(SK_NK * 16 * sizeof(SkStamp), ps);
  K->pairs = (SkRun::SkKey *)heap_caps_malloc(SK_MAX * sizeof(SkRun::SkKey), ps);
  const uint32_t in = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  const size_t free_in = heap_caps_get_free_size(in);  // (Wi-Fi needs ~65 KB of it)
  K->mf = (uint8_t *)heap_caps_calloc(SK_MAX, 3, free_in > 80000 ? in : ps);  // mf, ms, md (11 KB)
  K->rb = (int16_t(*)[4])heap_caps_malloc(SK_MAX * 8, free_in > 130000 ? in : ps);  // (29 KB)
  if (!K->p || !K->freel || !K->tmp || !K->vi || !K->relg || !K->key || !K->rec || !K->stamps || !K->pairs || !K->mf || !K->rb) {
    Serial.printf("shift: no room for Glow / Landing's carriers\n");
    sk_free(K);
    return nullptr;
  }
  K->ti = K->vi + SK_MAX, K->rel = K->vi + 2 * SK_MAX, K->all = K->vi + 3 * SK_MAX, K->gho = K->vi + 4 * SK_MAX;
  K->band[0] = K->vi + 5 * SK_MAX, K->band[1] = K->vi + 6 * SK_MAX;
  K->allg = K->relg + SK_MAX, K->rels = (uint8_t *)K->relg + 2 * SK_MAX, K->relu = (uint8_t *)K->relg + 3 * SK_MAX;
  K->mark = (uint8_t *)K->relg + 4 * SK_MAX, K->u8 = (uint8_t *)K->relg + 5 * SK_MAX;
  K->pkey = K->key + SK_MAX, K->ax = K->key + 2 * SK_MAX, K->ay = K->key + 3 * SK_MAX;
  K->ms = (int8_t *)K->mf + SK_MAX, K->md = (int8_t *)K->mf + 2 * SK_MAX;
  sk_pool(*K);
  K->rng = 0x2f6b1d3u, K->dslot = 255;
  sk_empty(K->cbb), sk_empty(K->cpb);
  for (int g = 0; g < SK_G; g++) sk_empty(K->g[g].bb), sk_empty(K->g[g].pb);
  sk_tempo(*K, M.tempo), sk_grain(*K, 0.35f), sk_stamps(*K);
  M.sk = K;
  return K;
}
static bool sk_mask_in_use(const SfRun &M, const SfMask *m) {
  if (!M.sk) return false;
  for (int g = 0; g < SK_G; g++) if (M.sk->g[g].used && M.sk->g[g].el.m == m) return true;
  return false;
}
static inline void sk_sync(SkRun &K, int i) {  // (the mirrors in internal RAM, after a carrier changed)
  const SkP &p = K.p[i];
  K.mf[i] = p.used ? 1 + p.fl : 0, K.ms[i] = p.src, K.md[i] = p.dest;
}
static int sk_new(SkRun &K) {
  if (!K.nfree) return -1;
  const int i = K.freel[--K.nfree];
  SkP &p = K.p[i];
  memset(&p, 0, sizeof p);
  p.used = 1, p.src = p.dest = -1, p.from = -1;
  if (i + 1 > K.hi) K.hi = i + 1;
  return i;
}
static inline void sk_kill(SkRun &K, int i) { K.p[i].used = 0, K.mf[i] = 0, K.freel[K.nfree++] = (int16_t)i; }
// Landing: Dot flow's dots (fw_sample) — one grid of the screen, rows 0.88 of a step apart, every other one half a step
// over; the step by the size (em × 0.046 within 1.9 .. 3.4, / √0.42: the user's 42 % "Dots"); a place's ink — 5 taps of
// its mask (≥ 0.38 — a dot)
static int sk_sample_dots(const SfEl &e, SkPl *out, int cap) {
  const SfMip &Z = e.m->mip[0];
  float st = e.em * 0.046f;
  st = (st < 1.9f ? 1.9f : st > 3.4f ? 3.4f : st) * 1.5430335f;
  const float rowH = st * 0.88f, o = st * 0.25f, rd = st * 0.42f;
  const float X0 = e.cx - e.m->iw * 0.5f - 2, Y0 = e.cy - e.m->ih * 0.5f - 2;
  auto A = [&](float u, float v) -> int {
    const int x = halo_floor(u + 0.5f), y = halo_floor(v + 0.5f);
    return (unsigned)x >= (unsigned)Z.w || (unsigned)y >= (unsigned)Z.h ? 0 : Z.d[y * Z.w + x];
  };
  int n = 0;
  const int j0 = halo_floor(Y0 / rowH), j1 = (int)ceilf((Y0 + Z.h) / rowH);
  for (int j = j0; j <= j1; j++) {
    const float y = j * rowH, sh = (j & 1) ? st * 0.5f : 0, v = y - Y0 - 0.5f;
    const int i0 = halo_floor((X0 - sh) / st), i1 = (int)ceilf((X0 + Z.w - sh) / st);
    for (int i = i0; i <= i1; i++) {
      const float x = i * st + sh, u = x - X0 - 0.5f;
      const int sum = 2 * A(u, v) + A(u - o, v) + A(u + o, v) + A(u, v - o) + A(u, v + o);  // (0 .. 6 × 255)
      if (sum < (int)(0.38f * 6 * 255)) continue;
      if (n >= cap) return n;
      const float c = sum >= 6 * 255 ? 1 : sum * (1 / (6 * 255.0f));
      out[n++] = {x, y, rd * (0.78f + 0.22f * c), e.a * (0.85f + 0.15f * c), 1, e.col};
    }
  }
  return n;
}
// Glow: a soft spot a step × step cell of the screen that has ink — at the ink's middle, carrying the cell's ink (px²):
// the spots of a still element, drawn, add up to its blurred self
static int sk_sample_spots(const SfEl &e, int s, SkPl *out, int cap) {
  const SfMip &Z = e.m->mip[0];
  const int X0 = (int)lroundf(e.cx - e.m->iw * 0.5f - 2), Y0 = (int)lroundf(e.cy - e.m->ih * 0.5f - 2);
  const int gx0 = halo_floor((float)X0 / s), gx1 = (int)ceilf((float)(X0 + Z.w) / s);
  const int gy0 = halo_floor((float)Y0 / s), gy1 = (int)ceilf((float)(Y0 + Z.h) / s);
  const int least = (int)(0.03f * s * s * 255);
  int n = 0;
  for (int gy = gy0; gy < gy1; gy++)
    for (int gx = gx0; gx < gx1; gx++) {
      int xa = gx * s - X0, xb = xa + s, ya = gy * s - Y0, yb = ya + s;
      xa = xa < 0 ? 0 : xa, ya = ya < 0 ? 0 : ya, xb = xb > Z.w ? Z.w : xb, yb = yb > Z.h ? Z.h : yb;
      int S = 0, SX = 0, SY = 0;
      for (int y = ya; y < yb; y++)
        for (int x = xa; x < xb; x++) {
          const int v = Z.d[y * Z.w + x];
          S += v, SX += v * x, SY += v * y;
        }
      if (S < least) continue;
      if (n >= cap) return n;
      const float inv = 1.0f / S;
      out[n++] = {X0 + SX * inv + 0.5f, Y0 + SY * inv + 0.5f, 0, e.a, S * (1 / 255.0f), e.col};
    }
  return n;
}
static int sk_group_new(SfRun &M, const SfEl &e, float t0) {
  SkRun &K = *M.sk;
  int gi = -1;
  for (int g = 0; g < SK_G && gi < 0; g++) if (!K.g[g].used) gi = g;
  if (gi < 0) return -1;
  const uint32_t us0 = micros();
  const int n = M.look == SFL_LAND ? sk_sample_dots(e, K.tmp, SK_PL) : sk_sample_spots(e, K.step, K.tmp, SK_PL);
  K.us_sample += micros() - us0;
  SkG &G = K.g[gi];
  memset(&G, 0, sizeof G);
  if (n) {
    G.pl = (SkPl *)heap_caps_malloc(n * sizeof(SkPl), MALLOC_CAP_SPIRAM);
    G.who = (int16_t *)heap_caps_malloc(n * sizeof(int16_t), MALLOC_CAP_SPIRAM);
    if (!G.pl || !G.who) { free(G.pl), free(G.who), G.pl = nullptr, G.who = nullptr; return -1; }
    memcpy(G.pl, K.tmp, n * sizeof(SkPl));
  }
  float x = 0, y = 0;
  for (int i = 0; i < n; i++) G.who[i] = -1, x += G.pl[i].x, y += G.pl[i].y;
  G.el = e, G.used = G.live = true, G.dir = 1, G.t0 = t0, G.n = n;
  G.cx = n ? x / n : e.cx, G.cy = n ? y / n : e.cy;
  sk_empty(G.bb), sk_empty(G.pb);
  return gi;
}
static void sk_group_free(SfRun &M, int gi) {
  SkRun &K = *M.sk;
  SkG &G = K.g[gi];
  const uint32_t t0 = micros();
  for (int i = 0; i < K.hi; i++) {
    if (!K.mf[i] || (K.ms[i] != gi && K.md[i] != gi)) continue;
    SkP &p = K.p[i];
    if (p.src == gi) p.src = -1;
    if (p.dest == gi) p.dest = -1;
    sk_sync(K, i);
  }
  if (G.pb[2] >= G.pb[0]) halo_damage_f(G.pb[0], G.pb[1], G.pb[2], G.pb[3]);
  free(G.pl), free(G.who);
  G.pl = nullptr, G.who = nullptr, G.used = G.live = false, G.n = 0;
  K.us_free += micros() - t0;
}
static void sk_clear(SfRun &M) {  // (every element and carrier gone: another look)
  SkRun *K = M.sk;
  if (!K) return;
  for (int g = 0; g < SK_G; g++) {
    SkG &G = K->g[g];
    if (!G.used) continue;
    if (G.pb[2] >= G.pb[0]) halo_damage_f(G.pb[0], G.pb[1], G.pb[2], G.pb[3]);
    free(G.pl), free(G.who);
    G.pl = nullptr, G.who = nullptr, G.used = G.live = false, G.n = 0;
  }
  if (K->cpb[2] >= K->cpb[0]) halo_damage_f(K->cpb[0], K->cpb[1], K->cpb[2], K->cpb[3]);
  sk_empty(K->cbb), sk_empty(K->cpb);
  sk_pool(*K);
  K->nrec = 0, K->ring_at = 0;
}
// How sharp an element is. Coming in — by its carriers, as Focus's piece sharpens on its own flight: it comes into focus
// over the last tenth of their way and is sharp as they get there (a clock of its own sharpened it after they had
// arrived — they stood as a cloud, then it focused; the user: "такт в такт", 28 Nov 2026). sk_frame sums their ways
static float sk_share(const SfRun &M, const SkG &G) {
  const float u = (M.t - G.t0) * M.sk->ide;
  if (G.dir > 0) return G.S;
  if (G.dir < 0) return G.sh0 * (1 - sf_smooth(0, 0.14f, u));
  return 1;
}
// Focus's melt on a carrier's own clock (sf_melt): soft fast, sharp slow
static float sk_melt(const SkP &p) {
  if (!p.fl) return 0;
  const float u = p.fl == 2 ? p.tau : 0, carry = p.melt0 * (1 - sf_smooth(0, 0.5f, u));
  if (p.fl != 2) return carry;
  const float m = p.leave ? sf_smooth(0, 0.35f, u) * (1 - sf_smooth(0.85f, 1, u)) : sf_smooth(0, 0.25f, u) * (1 - sf_smooth(0.3f, 0.8f, u));
  return carry > m ? carry : m;
}
// a carrier to a place (leave — towards it, going out); one on its way carries on at once, from where it is, with the
// speed it has
static void sk_fly(SfRun &M, int i, const SkPl &pl, bool leave, float delay, int dest) {
  SkRun &K = *M.sk;
  SkP &p = K.p[i];
  const bool moving = p.fl == 2;
  p.melt0 = sk_melt(p);
  p.src = p.dest >= 0 ? p.dest : p.src, p.dest = (int8_t)(leave ? -1 : dest);
  p.fl = 1, p.t0 = M.t + (moving ? 0 : delay), p.leave = leave, p.ghost = 0, p.inplace = 0, p.from = -1;
  p.tx = pl.x, p.ty = pl.y, p.tr = pl.r, p.ta = pl.a, p.tw = pl.w, p.tc = pl.c;
  p.curl = (sk_rnd(K) - 0.5f) * 2;
  sk_sync(K, i);
}
static int sk_spawn(SfRun &M, int host, const SkPl &pl, float delay, int dest) {  // out of a carrier there (or of nothing)
  SkRun &K = *M.sk;
  const int i = sk_new(K);
  if (i < 0) return -1;
  SkP &p = K.p[i];
  const SkP *h = host >= 0 ? &K.p[host] : nullptr;
  p.x = h ? h->x : pl.x, p.y = h ? h->y : pl.y, p.c = h ? h->c : pl.c, p.w = h ? h->w : pl.w;
  p.tx = pl.x, p.ty = pl.y, p.tr = pl.r, p.ta = pl.a, p.tw = pl.w, p.tc = pl.c;
  p.fl = 1, p.t0 = M.t + delay, p.from = (int16_t)host, p.inplace = !h, p.melt0 = 1, p.dest = (int8_t)dest;
  p.curl = (sk_rnd(K) - 0.5f) * 2;
  sk_sync(K, i);
  return i;
}
static void sk_fade(SfRun &M, int i) {  // nowhere to go: it goes out where it is
  const SkP &p = M.sk->p[i];
  const SkPl here = {p.x, p.y, p.r, 0, p.w, p.c};
  sk_fly(M, i, here, true, 0, -1);
}
static SkRun::SkKey *sk_pairs;
static void sk_sort(int16_t *idx, int n, const float *key) {  // (the keys beside their indices: the sort reads in order)
  SkRun::SkKey *P = sk_pairs;
  for (int q = 0; q < n; q++) P[q].k = key[idx[q]], P[q].i = idx[q];
  std::sort(P, P + n, [](const SkRun::SkKey &a, const SkRun::SkKey &b) { return a.k < b.k; });
  for (int q = 0; q < n; q++) idx[q] = P[q].i;
}
// one element's places from these carriers, in one order — the i-th to the i-th (fw_rank); none — out of the nearest
// of all the free ones (in place — out of nothing)
static void sk_match(SfRun &M, int16_t *V, int m, int gi, bool inplace, const int16_t *all, int nall, float dk) {
  SkRun &K = *M.sk;
  SkG &G = K.g[gi];
  const int n = G.n;
  const float d0 = G.t0 > M.t ? G.t0 - M.t : 0, dm = K.dmax * dk;
  if (!n) { for (int j = 0; j < m; j++) sk_fade(M, V[j]); return; }
  if (!m) {
    for (int i = 0; i < n; i++) {
      int host = -1;
      if (!inplace && nall) {
        float bd = 1e30f;
        const float px = G.pl[i].x, py = G.pl[i].y, *ax = K.ax, *ay = K.ay;
        // (out of a near one, not always the nearest: at most ~160 looked at — a screen of 1400 dots spawning 700 was
        // 1 M distances, ~90 ms in one frame)
        const int st = nall > 160 ? nall / 160 : 1, a0 = st > 1 ? i % st : 0;
        int best = a0;
        for (int a = a0; a < nall; a += st) {
          const float dx = ax[a] - px, dy = ay[a] - py, d = dx * dx + dy * dy;
          if (d < bd) bd = d, best = a;
        }
        host = all[best];
      }
      G.who[i] = (int16_t)sk_spawn(M, host, G.pl[i], d0 + sk_rnd(K) * dm, gi);
    }
    return;
  }
  for (int j = 0; j < m; j++) K.key[V[j]] = K.p[V[j]].x + 0.04f * K.p[V[j]].y;
  sk_sort(V, m, K.key);
  int16_t *T = K.ti;
  for (int i = 0; i < n; i++) T[i] = (int16_t)i, K.pkey[i] = G.pl[i].x + 0.04f * G.pl[i].y;
  sk_sort(T, n, K.pkey);
  uint8_t *u = K.u8;
  if (m >= n) {
    memset(u, 0, m);
    for (int i = 0; i < n; i++) {
      const int j = (int)((i + 0.5f) * m / n);
      u[j] = 1, sk_fly(M, V[j], G.pl[T[i]], false, d0 + sk_rnd(K) * dm, gi), G.who[T[i]] = V[j];
    }
    for (int j = 0; j < m; j++)
      if (!u[j]) { const int i = j * n / m; sk_fly(M, V[j], G.pl[T[i < n ? i : n - 1]], true, d0 + sk_rnd(K) * dm, -1); }
  } else {
    memset(u, 0, n);
    for (int j = 0; j < m; j++) {
      const int i = (int)((j + 0.5f) * n / m);
      u[i] = 1, sk_fly(M, V[j], G.pl[T[i]], false, d0 + sk_rnd(K) * dm, gi), G.who[T[i]] = V[j];
    }
    for (int i = 0; i < n; i++)
      if (!u[i]) {
        const int j = i * m / n;
        G.who[T[i]] = (int16_t)sk_spawn(M, inplace ? -1 : V[j < m ? j : m - 1], G.pl[T[i]], d0 + sk_rnd(K) * dm, gi);
      }
  }
}
// A new screen, carrier by carrier (as Dot flow's fw_apply, at once — a few ms: a screen has ~1400 dots or ~700 spots)
static void sk_apply(SfRun &M, const SfEl *els, int n, const SfOpt &o) {
  SkRun &K = *M.sk;
  const uint32_t us0 = micros();
  sk_pairs = K.pairs;
  const float now = M.t, dk = o.local ? 0.4f : 1;
  uint8_t *kept = K.mark;
  memset(kept, 0, SK_G);
  for (int k = 0; k < n; k++) {  // the same element: it stays (a flight to it carries on)
    K.newof[k] = -1;
    for (int g = 0; g < SK_G; g++) {
      SkG &G = K.g[g];
      if (G.used && G.live && !kept[g] && G.el.key == els[k].key) { G.el = els[k], K.newof[k] = (int8_t)g, kept[g] = 1; break; }
    }
  }
  int nrel = 0, ngh = 0;
  for (int g = 0; g < SK_G; g++) {  // the others leave: their carriers are free to go
    SkG &G = K.g[g];
    if (!G.used || !G.live || kept[g]) continue;
    G.sh0 = sk_share(M, G), G.dir = -1, G.live = false, G.t0 = now + (G.el.slot == K.dslot ? K.dval : 0);
    const bool gh = K.gh && (G.el.slot == SFT_ICON || G.el.slot == SFT_TICK);
    for (int i = 0; i < G.n; i++) {
      const int c = G.who[i];
      if (c < 0) continue;
      G.who[i] = -1;
      if (gh) K.gho[ngh++] = (int16_t)c;
      else K.rel[nrel] = (int16_t)c, K.rels[nrel] = G.el.slot, K.relg[nrel] = (int8_t)g, K.relu[nrel] = 0, nrel++;
    }
  }
  int nnew = 0;
  for (int k = 0; k < n; k++) {  // the new ones: their places
    if (K.newof[k] >= 0) continue;
    const int gi = sk_group_new(M, els[k], now + (els[k].slot == K.dslot ? K.dval : 0));
    K.newof[k] = (int8_t)gi;
    if (gi >= 0) K.nw[nnew++] = (int8_t)gi;
  }
  int nrest = 0;
  for (int q = 0; q < nnew; q++) {  // a slot to its slot (a clock digit into its digit)
    const int gi = K.nw[q];
    int m = 0;
    for (int r = 0; r < nrel; r++) if (!K.relu[r] && K.rels[r] == K.g[gi].el.slot) K.vi[m++] = K.rel[r], K.relu[r] = 1;
    if (m) sk_match(M, K.vi, m, gi, o.inplace, nullptr, 0, dk);
    else K.restg[nrest++] = (int8_t)gi;
  }
  int nall = 0;
  for (int r = 0; r < nrel; r++)
    if (!K.relu[r]) K.ax[nall] = K.p[K.rel[r]].x, K.ay[nall] = K.p[K.rel[r]].y, K.all[nall] = K.rel[r], K.allg[nall++] = K.relg[r];
  if (!nrest || o.inplace) {
    for (int a = 0; a < nall; a++) sk_fade(M, K.all[a]);
    for (int q = 0; q < nrest; q++) sk_match(M, K.vi, 0, K.restg[q], true, nullptr, 0, dk);
  } else {  // word to word: each old element's carriers to the nearest new one (their middles)
    for (int g = 0; g < SK_G; g++) K.ogx[g] = K.ogy[g] = 0, K.ogn[g] = 0;
    for (int a = 0; a < nall; a++) {
      const SkP &p = K.p[K.all[a]];
      const int g = K.allg[a];
      K.ogx[g] += p.x, K.ogy[g] += p.y, K.ogn[g]++;
    }
    for (int g = 0; g < SK_G; g++) {
      if (!K.ogn[g]) continue;
      const float x = K.ogx[g] / K.ogn[g], y = K.ogy[g] / K.ogn[g];
      float bd = 1e30f;
      K.ogto[g] = K.restg[0];
      for (int q = 0; q < nrest; q++) {
        const SkG &G = K.g[K.restg[q]];
        const float d = (G.cx - x) * (G.cx - x) + (G.cy - y) * (G.cy - y);
        if (d < bd) bd = d, K.ogto[g] = K.restg[q];
      }
    }
    for (int q = 0; q < nrest; q++) {
      const int gi = K.restg[q];
      int m = 0;
      for (int a = 0; a < nall; a++) if (K.ogto[K.allg[a]] == gi) K.vi[m++] = K.all[a];
      sk_match(M, K.vi, m, gi, false, K.all, nall, dk);
    }
  }
  if (ngh) {  // a delete: the icon's carriers fly into the bell and go out there
    int bg = -1;
    for (int g = 0; g < SK_G && bg < 0; g++) if (K.g[g].used && K.g[g].live && K.g[g].el.slot == SFT_BELL && K.g[g].n) bg = g;
    if (bg < 0) for (int q = 0; q < ngh; q++) sk_fade(M, K.gho[q]);
    else {
      const SkG &B = K.g[bg];
      for (int q = 0; q < ngh; q++) K.key[K.gho[q]] = K.p[K.gho[q]].x + 0.04f * K.p[K.gho[q]].y;
      sk_sort(K.gho, ngh, K.key);
      for (int i = 0; i < B.n; i++) K.ti[i] = (int16_t)i, K.pkey[i] = B.pl[i].x + 0.04f * B.pl[i].y;
      sk_sort(K.ti, B.n, K.pkey);
      for (int q = 0; q < ngh; q++) {
        const int c = K.gho[q];
        sk_fly(M, c, B.pl[K.ti[(int)((q + 0.5f) * B.n / ngh)]], true, sk_rnd(K) * 0.06f, -1);
        SkP &p = K.p[c];
        p.ghost = 1, p.ga = p.a * 0.6f, p.gdir = (int8_t)o.dir;  // (a light, not the icon: thinner — the bell is not covered)
      }
    }
  }
  const uint32_t us = micros() - us0;
  K.us_apply_max = us > K.us_apply_max ? us : K.us_apply_max, K.us_apply_now += us;
}
// a carrier each frame (fw_step's light flight): set off — the swarm's kick, then a spring to its place; past its place
// on an axis it stops there; on its clock the spring's remainder is taken in (40 → 85 %); light and size ease to the
// place's, the colour over the first third; landed — still on its place (a leaving one — gone)
static void sk_step(SfRun &M, SkRun &K, SkP &p, int i, float dt) {
  if (!p.fl) return;
  if (p.fl == 1) {
    if (M.t < p.t0) return;
    p.fl = 2, p.tau = 0, K.mf[i] = 3;
    if (p.inplace) p.x = p.tx, p.y = p.ty, p.a = 0, p.vx = p.vy = 0, p.r = p.tr, p.w = p.tw;
    else if (p.from >= 0) {
      const SkP &h = K.p[p.from];
      if (h.used) p.x = h.x, p.y = h.y, p.r = h.r * 0.6f, p.w = h.w;
      p.a = 0, p.vx = p.vy = 0;
    }
    p.c0 = p.c;
    const float dx = p.tx - p.x, dy = p.ty - p.y, dd = dx * dx + dy * dy, id = dd > 1 ? sf_rsqrt(dd) : 1, d = dd > 1 ? dd * id : 1;
    p.d0 = dd > 0.01f ? dd * sf_rsqrt(dd) : 0;
    const float cc = p.curl * 16 * K.kt * (d * 0.7f < 150 ? d * 0.7f : 150);  // (the swarm's curl × its speed 2)
    p.vx += -dy * id * cc + dx * K.v0, p.vy += dx * id * cc + dy * K.v0;
    if (p.ghost) p.vy -= 260 * K.kt, p.vx -= p.gdir * 160 * K.kt;  // (the icon's light: up and the finger's way, then round into the bell)
  }
  const float ta = p.ghost ? p.ga * (1 - sf_smooth(0.22f, 0.55f, p.tau)) : p.leave ? 0 : p.ta, tr = p.leave ? p.tr * 0.5f : p.tr;
  const float tau0 = p.tau;
  p.tau += dt * K.idc;
  p.tau = p.tau > 1 ? 1 : p.tau;
  const float ex = p.tx - p.x, ey = p.ty - p.y;
  p.vx += (K.k2 * ex - K.d2 * p.vx) * dt, p.vy += (K.k2 * ey - K.d2 * p.vy) * dt;
  float X = p.x + p.vx * dt, Y = p.y + p.vy * dt;
  if ((ex > 0 && X > p.tx) || (ex < 0 && X < p.tx)) X = p.tx, p.vx = 0;
  if ((ey > 0 && Y > p.ty) || (ey < 0 && Y < p.ty)) Y = p.ty, p.vy = 0;
  const float r0 = 1 - sf_smooth(0.4f, 0.85f, tau0), r1 = 1 - sf_smooth(0.4f, 0.85f, p.tau);
  if (r1 < r0) {
    const float k = r0 > 1e-5f ? r1 * sf_rcp(r0) : 0;
    X = p.tx - (p.tx - X) * k, Y = p.ty - (p.ty - Y) * k, p.vx *= k, p.vy *= k;
  }
  p.x = X, p.y = Y;
  float ea = (p.leave ? 12 : 14) * K.kt * dt, e8 = 16 * K.kt * dt;
  ea = ea < 1 ? ea : 1, e8 = e8 < 1 ? e8 : 1;
  if (p.ghost) p.a = ta;
  else p.a += (ta - p.a) * ea;
  p.r += (tr - p.r) * e8, p.w += (p.tw - p.w) * e8;
  if (!p.leave) {
    const float u = sf_smooth(0, 0.35f, p.tau);
    p.c.r = (uint8_t)(p.c0.r + (p.tc.r - p.c0.r) * u), p.c.g = (uint8_t)(p.c0.g + (p.tc.g - p.c0.g) * u), p.c.b = (uint8_t)(p.c0.b + (p.tc.b - p.c0.b) * u);
  }
  if (p.leave || p.ghost) {
    if (p.a < 0.012f && (p.tau > 0.2f || !p.ghost)) sk_kill(K, i);
    return;
  }
  if (p.tau >= 1 && fabsf(p.tx - p.x) < 0.35f && fabsf(p.ty - p.y) < 0.35f && fabsf(p.vx) + fabsf(p.vy) < 6 && fabsf(p.a - ta) < 0.012f &&
      fabsf(p.r - tr) < 0.03f)
    p.fl = 0, p.x = p.tx, p.y = p.ty, p.vx = p.vy = 0, p.a = p.ta, p.r = p.tr, p.w = p.tw, p.c = p.tc, p.melt0 = 0, K.mf[i] = 1;
}
static void sk_land1(SkRun &K, SkP &p, int i) {  // (Always On: time stands still — every flight ends at once)
  if (!p.fl) return;
  if (p.leave || p.ghost) { sk_kill(K, i); return; }
  p.fl = 0, p.x = p.tx, p.y = p.ty, p.vx = p.vy = 0, p.a = p.ta, p.r = p.tr, p.w = p.tw, p.c = p.tc, p.melt0 = 0, p.tau = 1, K.mf[i] = 1;
}

// ================= Screens and gestures (Dot flow's) =================
static void sf_show(SfRun &M, const FaceLayer &L, uint8_t s, int n, const char *label, SfOpt o) {
  M.home_at = 0;  // (another screen: not back to the face by itself)
  if (!M.at_set && !o.local) o.atx = SF_CX, o.aty = SF_CY;
  else if (M.at_set) o.atx = M.atx, o.aty = M.aty;
  if (!o.local && !o.dir && s != M.scr && o.vert == 0) o.vert = s == SFS_FACE ? -1 : M.scr == SFS_FACE ? 1 : 0;
  sf_build(M, L, s, n, label, sf_b);
  SfEl *els = M.els;
  const int ne = sf_elements(M, L, sf_b, els);
  if (sf_carry(M.look) && M.sk) sk_apply(M, els, ne, o);
  else if (M.look == SFL_FOCUS2) sf_apply2(M, els, ne, o);
  else sf_apply(M, els, ne, o);
  M.scr = s, M.scr_n = (uint8_t)n, M.scr_label = label;
  if (!o.local) halo_heavy();
}
static SfOpt sf_opt(int dir = 0, bool inplace = false) { SfOpt o = {false, inplace, dir, 0, SF_CX, SF_CY}; return o; }
#define SF_HOME_S 1.8f  // "no notifications" stays this long, then the face again (as a swipe up)
static void sf_open_notes(SfRun &M, const FaceLayer &L, int dir) {
  if (M.nunread) sf_show(M, L, SFS_NOTE, M.unread[0], nullptr, sf_opt(dir));
  else sf_show(M, L, SFS_EMPTY, 0, nullptr, sf_opt(dir, true)), M.home_at = M.t + SF_HOME_S;
}
static int sf_pos(const SfRun &M, int n) { for (int k = 0; k < M.nunread; k++) if (M.unread[k] == n) return k; return -1; }
// This one goes: the light of its icon flies an arc into the bell (out with the finger and up), the bell rings and the
// count goes down as it gets there; the next one flows into its place. The last one: "no notifications" at once, and
// SF_HOME_S on — the face, as a swipe up would
static void sf_bell_ring(SfRun &M) {  // the light got to the bell: it rings; the count changes now (and quicker)
  M.bell_on = true, M.bell_t0 = M.t;
  for (int c = 0; c < SF_PIECES; c++) {
    SfPiece &P = M.pc[c];
    if (P.used && !P.dying && P.main.slot == SFT_COUNT && P.delay > 0) P.delay = 0, P.durk = 0.65f;
  }
}
static void sf_delete(SfRun &M, const FaceLayer &L, int dir) {
  M.after = 0;
  const int k = sf_pos(M, M.scr_n);
  if (k >= 0) {
    for (int q = k; q + 1 < M.nunread; q++) M.unread[q] = M.unread[q + 1];
    M.nunread--;
  }
  if (sf_carry(M.look) && M.sk) {  // Glow, Landing: the icon's carriers fly into the bell; it rings as they get there,
    SkRun &K = *M.sk;                 // the count changes then
    bool bell = false;
    for (int g = 0; g < SK_G; g++) {
      const SkG &G = K.g[g];
      if (!G.used || !G.live) continue;
      if (G.el.slot == SFT_BELL) bell = true;
      if (G.el.slot == SFT_ICON || G.el.slot == SFT_TICK)
        M.bell_gcol = {(uint8_t)((SFC_BELL.r + G.el.col.r) / 2), (uint8_t)((SFC_BELL.g + G.el.col.g) / 2), (uint8_t)((SFC_BELL.b + G.el.col.b) / 2)};
    }
    K.gh = true, K.dslot = SFT_COUNT, K.dval = 0.22f / K.kt;
    if (!M.nunread) sf_show(M, L, SFS_EMPTY, 0, nullptr, sf_opt(dir, true)), M.home_at = M.t + SF_HOME_S;
    else {
      const int j = k < 0 ? 0 : k >= M.nunread ? M.nunread - 1 : k;
      sf_show(M, L, SFS_NOTE, M.unread[j], nullptr, sf_opt(dir));
    }
    K.gh = false, K.dslot = 255, K.dval = 0;
    if (bell) K.ring_at = M.t + 0.26f / K.kt;
    return;
  }
  // the light: a copy of the icon (its soft picture alone — the icon itself turns into the next one), from where it is
  int ic = -1;
  for (int c = 0; c < SF_PIECES && ic < 0; c++) {
    const SfPiece &P = M.pc[c];
    if (P.used && !P.dying && (P.main.slot == SFT_ICON || P.main.slot == SFT_TICK)) ic = c;
  }
  SfPiece *G = nullptr;
  if (ic >= 0) {
    const int c = sf_free_piece(M);
    if (c >= 0 && c != ic) {
      const SfPiece &I = M.pc[ic];
      G = &M.pc[c];
      memset(G, 0, sizeof *G);
      G->used = G->dying = true, G->ghost = 1, G->main = I.main, G->nl = 1;
      G->l[0].el = I.main, G->l[0].a = G->l[0].a0 = 1, G->l[0].dir = -1, G->l[0].sh0 = 0;
      G->x = I.x, G->y = I.y, G->w = I.w, G->h = I.h, G->tau = 1, G->melt0 = 1, G->durk = 1.1f;  // (soft from its first frame)
      G->bb[2] = G->pbb[2] = -1, G->lx = G->x, G->ly = G->y;
      M.bell_gcol = {(uint8_t)((SFC_BELL.r + I.main.col.r) / 2), (uint8_t)((SFC_BELL.g + I.main.col.g) / 2),
                     (uint8_t)((SFC_BELL.b + I.main.col.b) / 2)};
    }
  }
  if (!M.nunread) {
    sf_show(M, L, SFS_EMPTY, 0, nullptr, sf_opt(dir, true));
    M.home_at = M.t + SF_HOME_S;
  } else {
    const int j = k < 0 ? 0 : k >= M.nunread ? M.nunread - 1 : k;
    sf_show(M, L, SFS_NOTE, M.unread[j], nullptr, sf_opt(dir));
  }
  if (!G) return;
  const SfPiece *B = nullptr;
  SfPiece *N = nullptr;
  for (int c = 0; c < SF_PIECES; c++) {
    SfPiece &P = M.pc[c];
    if (!P.used || P.dying) continue;
    if (P.main.slot == SFT_BELL) B = &P;
    else if (P.main.slot == SFT_COUNT) N = &P;
  }
  if (!B) { G->used = false; return; }
  const float p[8] = {G->x, G->y, G->x - dir * 70.0f, B->ty - 34, B->tx, B->ty, G->w, G->h};
  memcpy(G->path, p, sizeof p);
  G->tx = B->tx, G->ty = B->ty, G->tw = G->w * 0.2f, G->th = G->h * 0.2f, G->tau = 0;
  if (N && N->tau < 1) N->delay = 1.2f * SF_TDUR[M.tempo] / 0.6f;  // (the number waits for the light — at most this long)
}
static void sf_press(SfRun &M, const FaceLayer &L, int pill) {  // a button: a tick, a second to read it, then it goes
  sf_show(M, L, SFS_DONE, M.scr_n, M.plabel[pill], sf_opt());
  M.after = 1, M.after_wait = 1.0f, M.after_at = -1;
}
static int sf_step1(const SfRun &M, int delta) {
  const int k = sf_pos(M, M.scr_n), n = M.nunread ? M.nunread : 1;
  return M.unread[((k < 0 ? 0 : k) + delta + n) % n];
}
static void sf_side(SfRun &M, const FaceLayer &L, int delta) {  // −1 left to right, +1 right to left
  if (M.scr != SFS_DONE) M.after = 0;  // (the tick goes by itself: without this it stayed)
  if (M.scr == SFS_FACE) sf_open_notes(M, L, delta);
  else if (M.scr == SFS_NOTE) {
    if (delta > 0) sf_delete(M, L, delta);
    else sf_show(M, L, SFS_NOTE, sf_step1(M, -1), nullptr, sf_opt(delta));
  }
}
static void sf_down(SfRun &M, const FaceLayer &L) { if (M.scr == SFS_FACE) M.after = 0, sf_open_notes(M, L, 0); }
static void sf_up(SfRun &M, const FaceLayer &L) { if (M.scr != SFS_FACE) M.after = 0, sf_show(M, L, SFS_FACE, 0, nullptr, sf_opt()); }
static void sf_tapped(SfRun &M, const FaceLayer &L, float x, float y) {
  if (M.scr == SFS_NOTE && M.nunread) sf_show(M, L, SFS_NOTE, sf_step1(M, 1), nullptr, sf_opt());
  else if (M.scr == SFS_MENU) {
    for (int k = 0; k < M.npills; k++) {
      const float *P = M.pills[k];
      if (x >= P[0] - 8 && x <= P[0] + P[2] + 8 && y >= P[1] - 8 && y <= P[1] + P[3] + 8) return sf_press(M, L, k);
    }
    sf_show(M, L, SFS_NOTE, M.scr_n, nullptr, sf_opt());  // (past the buttons: back to it)
  }
}
static void sf_hold(SfRun &M, const FaceLayer &L) { if (M.scr == SFS_NOTE) M.after = 0, sf_show(M, L, SFS_MENU, M.scr_n, nullptr, sf_opt()); }
static void sf_refill(SfRun &M) { M.nunread = 3; for (int k = 0; k < 3; k++) M.unread[k] = k; }
// The screens a finger may open, made ahead while the watch is still: their masks are kept (a swipe finds them made)
static void sf_prewarm(SfRun &M, const FaceLayer &L) {
  if (M.pre_i >= 15) return;
  const int i = M.pre_i++;
  // (building a menu sets the buttons the taps read: kept as they are)
  const uint8_t sv = M.nunread;
  const int np = M.npills;
  float sp[2][4];
  const char *sl[2] = {M.plabel[0], M.plabel[1]};
  memcpy(sp, M.pills, sizeof sp);
  SfBuild &b = sf_pb;
  SfEl *els = M.els;
  b.n = 0;
  if (i < 3) M.nunread = (uint8_t)(3 - i), sf_build(M, L, SFS_NOTE, i, nullptr, b);
  else if (i < 6) M.nunread = (uint8_t)(3 - (i - 3)), sf_build(M, L, SFS_MENU, i - 3, nullptr, b);
  else if (i < 9) {
    const SfNote &N = SF_NOTES[i - 6];
    for (int k = 0; k < N.nb; k++) M.nunread = (uint8_t)(3 - (i - 6)), sf_build(M, L, SFS_DONE, i - 6, sf_nbtn(i - 6, k), b), sf_elements(M, L, b, els);
    b.n = 0;
  } else if (i == 9) M.nunread = 0, sf_build(M, L, SFS_EMPTY, 0, nullptr, b);
  else {  // the clock's digits, every one (a minute changes one in place)
    static const char *const D[10] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
    for (int k = (i - 10) * 2; k < (i - 10) * 2 + 2 && k < 10; k++) sf_add(b, 1, D[k], 0, 0, 0, 158, SFC_TIME, SFT_T0);
  }
  sf_elements(M, L, b, els);
  M.nunread = sv, M.npills = np, memcpy(M.pills, sp, sizeof sp), M.plabel[0] = sl[0], M.plabel[1] = sl[1];
}

// ================= The layer =================
static void sf_layer_free(FaceRun &R) {
  SfRun *M = R.sf;
  if (!M) return;
  for (int k = 0; k < M->nmask; k++) free(M->masks[k]);
  sk_free(M->sk);
  free(M);
  R.sf = nullptr;
}
static void sf_layer_build(const FaceScreen &S, int i) {
  FaceRun &R = S.run[i];
  for (int k = 0; k < 78; k++) sf_rim[k] = (uint8_t)(77 * (1 - sf_ss(k / 77.0f)) + 0.5f);
  sk_lut_init();
  for (int c = 0; c < 2; c++)
    if (!sf_buf[c]) {
      const uint32_t in = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
      const size_t bytes = 5 * (SF_HN + SF_QN + SF_EN) * sizeof(int32_t);
      sf_buf[c] = heap_caps_get_free_size(in) > 100000 ? (int32_t *)heap_caps_malloc(bytes, in) : nullptr;  // (read a lot)
      sf_buf_in = sf_buf[c] != nullptr;
      if (!sf_buf[c]) sf_buf[c] = (int32_t *)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    }
  SfRun *M = (SfRun *)heap_caps_calloc(1, sizeof(SfRun), MALLOC_CAP_SPIRAM);
  if (!M || !sf_buf[0] || !sf_buf[1]) { free(M); return; }
  sf_refill(*M);
  M->scr = SFS_FACE, M->minute = -1, M->box[2] = -1, M->tempo = 1, M->rng = 0x9e3779b9u;
  R.sf = M;
}
// Another look: what is on screen goes, the screen comes again in place in the new look (pieces ↔ carriers; Glow's
// grain — the spots sampled again)
static void sf_relook(SfRun &M, const FaceLayer &L, int look) {
  for (int c = 0; c < SF_PIECES; c++) {
    SfPiece &P = M.pc[c];
    if (!P.used) continue;
    if (P.pbb[2] >= P.pbb[0]) halo_damage_f(P.pbb[0], P.pbb[1], P.pbb[2], P.pbb[3]);
    P.used = false;
  }
  sk_clear(M);
  M.look = look, M.bell_on = false;
  if (M.box[2] >= M.box[0]) halo_damage_f(M.box[0], M.box[1], M.box[2], M.box[3]);
  if (M.seen) sf_show(M, L, M.scr, M.scr_n, M.scr_label, sf_opt(0, true));
}
static void sf_settings(SfRun &M, const FaceLayer &L) {
  const int p2 = (int)L.p2, p3 = (int)L.p3;
  if (M.seen && p2 == M.lp2 && p3 == M.lp3) return;
  int look = p2 % 8;
  if (look > SFL_FOCUS2) look = SFL_FOCUS;
  const int tempo = p2 / 8 % 4 % 3, refill = p3 % 16, gr = p3 / 16 % 128;  // (p3: + 16 × (Glow's grain + 1) — 0: 35)
  const bool first = !M.seen;
  M.tempo = tempo;
  if (sf_carry(look) && !sk_get(M)) look = SFL_FOCUS;  // (no room for the carriers: Focus)
  const int step = M.sk ? M.sk->step : 0;
  if (M.sk) sk_tempo(*M.sk, tempo), sk_grain(*M.sk, gr > 0 ? (gr - 1) / 100.0f : 0.35f);
  if (first) M.look = look;
  else if (look != M.look || (look == SFL_GLOW && M.sk->step != step)) sf_relook(M, L, look);
  if (!first && refill != M.lp3 % 16) sf_refill(M), M.after = 0, sf_show(M, L, SFS_NOTE, 0, nullptr, sf_opt());
  M.lp2 = p2, M.lp3 = p3;
}
static void sf_commands(SfRun &M, const FaceLayer &L) {
  static uint32_t seen;
  if (seen == sf_cmd_seq) return;
  seen = sf_cmd_seq;
  if (sf_cmd_look >= 0) {
    int lk = sf_cmd_look % 5;
    sf_cmd_look = -1;
    if (sf_carry(lk) && !sk_get(M)) lk = SFL_FOCUS;
    if (lk != M.look) sf_relook(M, L, lk);
  }
  if (sf_cmd_refill) sf_cmd_refill = false, sf_refill(M), M.after = 0, sf_show(M, L, SFS_NOTE, 0, nullptr, sf_opt());
  const int g = sf_cmd_gesture;
  sf_cmd_gesture = 0;
  if (g == 1) sf_down(M, L);
  else if (g == 2) sf_up(M, L);
  else if (g == 3) sf_side(M, L, 1);
  else if (g == 4) sf_side(M, L, -1);
  else if (g == 5) {
    const bool menu = M.scr == SFS_MENU && M.npills;
    sf_tapped(M, L, menu ? M.pills[0][0] + 20 : SF_CX, menu ? M.pills[0][1] + 20 : SF_CY);
  } else if (g == 6) sf_hold(M, L);
}
static inline float sf_vx(const SfRun &M, float x) { return halo_view_x(M.v, M.cx + (x - SF_CX) * M.sc); }
static inline float sf_vy(const SfRun &M, float y) { return halo_view_y(M.v, M.cy + (y - SF_CY) * M.sc); }
// a piece's pictures as this frame draws them: where, how big, how blurred, which way
// The bell rings (the light of a deleted one got to it): a swing from its handle that dies away — (1 − u)², still at its
// end — and a glow of the light's colour; on their own clock, a second and 0.6 s at the normal tempo. h — its height
static bool sf_bell_fx(SfRun &M, float h, float &bdx, float &bdy, float &bth, float &bglow) {
  bdx = bdy = bth = bglow = 0;
  const float tk = SF_TDUR[M.tempo] / 0.6f, age = M.t - M.bell_t0, u = age / tk, ug = age / (0.6f * tk);
  if (u < 1) {
    const float e = 1 - u, r = h * 0.46f;
    bth = 0.26f * sinf(2 * HALO_PI * 2.1f * u) * sf_smooth(0, 0.06f, u) * e * e;
    bdx = -r * sinf(bth), bdy = r * cosf(bth) - r;
  }
  if (ug < 1) bglow = 0.7f * sf_smooth(0, 0.18f, ug) * (1 - sf_smooth(0.18f, 1, ug));
  const bool on = u < 1 || ug < 1;
  if (!on) M.bell_on = false;
  return on;
}
static void sf_draws(SfRun &M, SfPiece &c) {
  const SfLookK &K = SF_K[M.look == SFL_LIQUID ? 0 : 1];
  const float melt = sf_melt(M, c), ss = M.sc * M.v.s, X = sf_vx(M, c.x), Y = sf_vy(M, c.y);
  float b0 = 1e9f, b1 = 1e9f, b2 = -1e9f, b3 = -1e9f;
  float bdx = 0, bdy = 0, bth = 0, bglow = 0;
  c.fxon = false;
  if (M.bell_on && !c.dying && c.main.slot == SFT_BELL) c.fxon = sf_bell_fx(M, c.h, bdx, bdy, bth, bglow);
  // Sharpness follows the flight's clock, not its stop (sf_share): the element's sharp self comes in or goes where it
  // stands at rest — still; only the soft picture moves (a sharp one moved a whole pixel at a time: it stepped)
  for (int k = 0; k < c.nl && M.ndr < SF_DRAWS; k++) {
    const SfLayer &l = c.l[k];
    const SfMask *m = l.el.m;
    float a = l.a * l.el.a * M.v.a;
    if (c.ghost) a *= 0.9f * sf_smooth(0, 0.1f, c.tau);  // (the light comes up as it leaves)
    if (a < 0.02f || !m) continue;
    const float ks = sf_share(M, c, l);
    if (ks > 0 && (ss == 1.0f || (M.sc != 1.0f && ss >= 0.5f))) {
      // (another size of the layer — a round board's is always 0.83 of the watch's: the sharp self read smoothly at that
      // size. Without it Focus stayed soft there for good, 20 Dec 2026. At 100 % — as it was: sharp once Halo's zoom ends)
      const float ox = roundf(sf_vx(M, l.el.cx) - (m->iw * 0.5f + 2)), oy = roundf(sf_vy(M, l.el.cy) - (m->ih * 0.5f + 2));
      if (a * ks >= 0.02f && (ss != 1.0f || bth != 0 || bdx != 0 || bdy != 0)) {  // (ringing: turned, off by less than a pixel)
        SfDraw &E = M.dr[M.ndr++];
        E = {};
        E.m = m, E.X = sf_vx(M, l.el.cx) + bdx * ss, E.Y = sf_vy(M, l.el.cy) + bdy * ss, E.isx = E.isy = 1, E.a = a * ks, E.mode = 3;
        E.cs = cosf(bth) / ss, E.sn = sinf(bth) / ss;  // (the way back: from the screen to its mask)
        E.r5 = l.el.col.r * (31 / 255.0f), E.g6 = l.el.col.g * (63 / 255.0f), E.b5 = l.el.col.b * (31 / 255.0f);
        const float hx = (m->iw * 0.5f + 2) * ss * ss, hy = (m->ih * 0.5f + 2) * ss * ss;  // (cs, sn hold 1 / ss)
        const float ex = fabsf(hx * E.cs) + fabsf(hy * E.sn) + 1, ey = fabsf(hx * E.sn) + fabsf(hy * E.cs) + 1;
        E.x0 = E.X - ex, E.y0 = E.Y - ey, E.x1 = E.X + ex, E.y1 = E.Y + ey;
        b0 = fminf(b0, E.x0), b1 = fminf(b1, E.y0), b2 = fmaxf(b2, E.x1), b3 = fmaxf(b3, E.y1);
      } else if (a * ks >= 0.02f) {
        SfDraw &E = M.dr[M.ndr++];
        E = {};
        E.m = m, E.X = ox + m->iw * 0.5f + 2, E.Y = oy + m->ih * 0.5f + 2, E.isx = E.isy = 1, E.a = a * ks, E.mode = 0;
        E.ix = (int16_t)ox, E.iy = (int16_t)oy;
        E.r5 = l.el.col.r * (31 / 255.0f), E.g6 = l.el.col.g * (63 / 255.0f), E.b5 = l.el.col.b * (31 / 255.0f);
        E.x0 = ox, E.y0 = oy, E.x1 = ox + m->iw + 4, E.y1 = oy + m->ih + 4;
        b0 = fminf(b0, E.x0), b1 = fminf(b1, E.y0), b2 = fmaxf(b2, E.x1), b3 = fmaxf(b3, E.y1);
      }
      a *= 1 - ks;
      // (its soft picture nearly gone under the sharp one — not worth its cost: a few % of light, half a frame's drawing)
      if (a < (sf_focusish(M.look) ? 0.07f : 0.02f) || M.ndr >= SF_DRAWS) continue;
    }
    // its shape: its own proportions (0) … its box's (1)
    const float rx = c.w / m->iw, ry = c.h / m->ih, g = halo_sqrt(rx * ry), st = K.stretch;
    float sx = st > 0 ? powf(g, 1 - st) * powf(rx, st) : g, sy = st > 0 ? powf(g, 1 - st) * powf(ry, st) : g;
    sx = (sx < 0.04f ? 0.04f : sx) * ss, sy = (sy < 0.04f ? 0.04f : sy) * ss;
    const float sig = melt * (l.el.pill ? 3 : K.b0 + K.b1 * fminf(c.w, c.h)) * ss;  // (a thin outline: little blur)
    const float smean = halo_sqrt(sx * sy), smin = sx < sy ? sx : sy;
    float lv = log2f(1 + sig / smean / 0.6f), lmin = smin < 1 ? -log2f(smin) : 0;
    lv = lv > lmin ? lv : lmin;
    // Focus: its soft picture is never sharper than level 2 (σ ≈ 2.4 px — the 4 px grid): its last stretch to sharp is
    // the sharp self coming in over it. The 2 px grid for a nearly sharp text was the dearest frame of all, right at the
    // end — frames of 33 ms just as the screen settled
    if (sf_focusish(M.look) && lv < 2) lv = 2;
    if (lv > m->nl - 1.001f) lv = m->nl - 1.001f;
    SfDraw &D = M.dr[M.ndr++];
    D.m = m, D.X = X, D.Y = Y, D.isx = 1 / sx, D.isy = 1 / sy, D.a = a, D.melt = melt;
    D.r5 = l.el.col.r * (31 / 255.0f), D.g6 = l.el.col.g * (63 / 255.0f), D.b5 = l.el.col.b * (31 / 255.0f);
    const float ox = X - (m->iw * 0.5f + 2) * sx, oy = Y - (m->ih * 0.5f + 2) * sy;
    if (lv < 0.01f && fabsf(sx - 1) < 1e-3f && fabsf(sy - 1) < 1e-3f && fabsf(ox - roundf(ox)) < 1e-3f && fabsf(oy - roundf(oy)) < 1e-3f && melt <= 0) {
      D.mode = 0, D.ix = (int16_t)roundf(ox), D.iy = (int16_t)roundf(oy), D.k0 = 0, D.fr = 0;
    } else {
      if (lv < 1) lv = 1;  // (read every 2 px: from the copy a half the size at least)
      // (blurred enough for a node every 4 px from level 1.75: σ ≈ 2 px; a blend near a level's end — that level alone)
      D.mode = lv < 1.75f ? 1 : 2, D.k0 = (uint8_t)lv, D.fr = lv - D.k0;
      if (D.fr < 0.12f) D.fr = 0;
      else if (D.fr > 0.88f && D.k0 + 1 < m->nl) D.k0++, D.fr = 0;
    }
    const int kr = D.k0 + (D.fr > 0.001f ? 1 : 0);
    const float reach = 1.5f * (1 << kr);  // (its margin at the coarsest level it reads: past 1.5 cells under 2 % — skipped)
    D.x0 = X - (m->iw * 0.5f + reach) * sx, D.x1 = X + (m->iw * 0.5f + reach) * sx;
    D.y0 = Y - (m->ih * 0.5f + reach) * sy, D.y1 = Y + (m->ih * 0.5f + reach) * sy;
    b0 = fminf(b0, D.x0), b1 = fminf(b1, D.y0), b2 = fmaxf(b2, D.x1), b3 = fmaxf(b3, D.y1);
  }
  if (bglow > 0.02f && (ss == 1.0f || (M.sc != 1.0f && ss >= 0.5f)) && c.main.m && M.ndr < SF_DRAWS) {  // the glow: its own picture, much blurred
    const SfMask *m = c.main.m;
    SfDraw &D = M.dr[M.ndr++];
    D = {};
    D.m = m, D.X = X + bdx * ss, D.Y = Y + bdy * ss, D.isx = D.isy = 1 / ss, D.a = bglow * M.v.a, D.mode = 2;
    D.k0 = (uint8_t)(m->nl > 3 ? 3 : m->nl - 1), D.fr = 0;
    D.r5 = M.bell_gcol.r * (31 / 255.0f), D.g6 = M.bell_gcol.g * (63 / 255.0f), D.b5 = M.bell_gcol.b * (31 / 255.0f);
    const float reach = 1.5f * (1 << D.k0);
    D.x0 = D.X - (m->iw * 0.5f + reach) * ss, D.x1 = D.X + (m->iw * 0.5f + reach) * ss;
    D.y0 = D.Y - (m->ih * 0.5f + reach) * ss, D.y1 = D.Y + (m->ih * 0.5f + reach) * ss;
    b0 = fminf(b0, D.x0), b1 = fminf(b1, D.y0), b2 = fmaxf(b2, D.x1), b3 = fmaxf(b3, D.y1);
  }
  c.bb[0] = b0, c.bb[1] = b1, c.bb[2] = b2, c.bb[3] = b3;
}
// Glow, Landing: an element's sharp self, still at its rest place (sf_draws' way: whole pixels; turned when the bell
// rings; read smoothly while Halo zooms the view), and the bell's glow; bb — grown by what it covers
static void sk_sharp(SfRun &M, const SfEl &e, float a, float bdx, float bdy, float bth, float bglow, float *bb) {
  const SfMask *m = e.m;
  const float ss = M.sc * M.v.s;
  if (a >= 0.02f && M.ndr < SF_DRAWS) {
    SfDraw &E = M.dr[M.ndr++];
    E = {};
    E.m = m, E.a = a, E.isx = E.isy = 1;
    E.r5 = e.col.r * (31 / 255.0f), E.g6 = e.col.g * (63 / 255.0f), E.b5 = e.col.b * (31 / 255.0f);
    if (ss == 1.0f || (M.sc != 1.0f && ss >= 0.5f)) {  // (another size of the layer: as sf_draws)
      const float ox = roundf(sf_vx(M, e.cx) - (m->iw * 0.5f + 2)), oy = roundf(sf_vy(M, e.cy) - (m->ih * 0.5f + 2));
      if (ss != 1.0f || bth != 0 || bdx != 0 || bdy != 0) {  // (ringing: turned, off by less than a pixel)
        E.X = sf_vx(M, e.cx) + bdx * ss, E.Y = sf_vy(M, e.cy) + bdy * ss, E.mode = 3, E.cs = cosf(bth) / ss, E.sn = sinf(bth) / ss;
        const float hx = (m->iw * 0.5f + 2) * ss * ss, hy = (m->ih * 0.5f + 2) * ss * ss;
        const float ex = fabsf(hx * E.cs) + fabsf(hy * E.sn) + 1, ey = fabsf(hx * E.sn) + fabsf(hy * E.cs) + 1;
        E.x0 = E.X - ex, E.y0 = E.Y - ey, E.x1 = E.X + ex, E.y1 = E.Y + ey;
      } else {
        E.X = ox + m->iw * 0.5f + 2, E.Y = oy + m->ih * 0.5f + 2, E.mode = 0, E.ix = (int16_t)ox, E.iy = (int16_t)oy;
        E.x0 = ox, E.y0 = oy, E.x1 = ox + m->iw + 4, E.y1 = oy + m->ih + 4;
      }
    } else {  // (Halo zooms the view: read smoothly, from a smaller copy as it shrinks)
      const float X = sf_vx(M, e.cx), Y = sf_vy(M, e.cy);
      float lv = ss < 1 ? log2f(1 / ss) : 0;
      lv = lv < 1 ? 1 : lv > m->nl - 1.001f ? m->nl - 1.001f : lv;
      E.X = X, E.Y = Y, E.isx = E.isy = 1 / ss, E.mode = lv < 1.75f ? 1 : 2, E.k0 = (uint8_t)lv, E.fr = lv - E.k0;
      if (E.fr < 0.12f) E.fr = 0;
      else if (E.fr > 0.88f && E.k0 + 1 < m->nl) E.k0++, E.fr = 0;
      const float reach = 1.5f * (1 << (E.k0 + (E.fr > 0.001f ? 1 : 0)));
      E.x0 = X - (m->iw * 0.5f + reach) * ss, E.x1 = X + (m->iw * 0.5f + reach) * ss;
      E.y0 = Y - (m->ih * 0.5f + reach) * ss, E.y1 = Y + (m->ih * 0.5f + reach) * ss;
    }
    sk_grow(bb, E.x0, E.y0, E.x1, E.y1);
  }
  if (bglow > 0.02f && (ss == 1.0f || (M.sc != 1.0f && ss >= 0.5f)) && M.ndr < SF_DRAWS) {  // the glow: its own picture, much blurred
    SfDraw &D = M.dr[M.ndr++];
    D = {};
    D.m = m, D.X = sf_vx(M, e.cx) + bdx * ss, D.Y = sf_vy(M, e.cy) + bdy * ss, D.isx = D.isy = 1 / ss, D.a = bglow, D.mode = 2;
    D.k0 = (uint8_t)(m->nl > 3 ? 3 : m->nl - 1), D.fr = 0;
    D.r5 = M.bell_gcol.r * (31 / 255.0f), D.g6 = M.bell_gcol.g * (63 / 255.0f), D.b5 = M.bell_gcol.b * (31 / 255.0f);
    const float reach = 1.5f * (1 << D.k0);
    D.x0 = D.X - (m->iw * 0.5f + reach) * ss, D.x1 = D.X + (m->iw * 0.5f + reach) * ss;
    D.y0 = D.Y - (m->ih * 0.5f + reach) * ss, D.y1 = D.Y + (m->ih * 0.5f + reach) * ss;
    sk_grow(bb, D.x0, D.y0, D.x1, D.y1);
  }
}
// Glow, Landing — a frame: the elements' clocks, every carrier a step and (if it shows) its record as drawn, the sharp
// elements, what changed damaged (each element: where its moving carriers are and where they were). Returns: something
// still moves
static bool sk_frame(SfRun &M, FaceRun &R, float dt) {
  SkRun &K = *M.sk;
  const uint32_t t0 = micros();
  bool moving = false;
  if (K.ring_at > 0) {
    moving = true;
    if (M.t >= K.ring_at || fc_calm) K.ring_at = 0, M.bell_on = !fc_calm, M.bell_t0 = M.t;
  }
  for (int g = 0; g < SK_G; g++) {
    SkG &G = K.g[g];
    if (!G.used) continue;
    const float u = (M.t - G.t0) * K.ide;
    if (G.dir < 0 && (u >= 1 || fc_calm)) { sk_group_free(M, g); continue; }
    if (G.dir > 0 && ((u >= 1 && G.S >= 0.999f) || u >= 2 || fc_calm)) G.dir = 0;
    if (G.dir) moving = true;
    G.sh = sk_share(M, G);
    G.ws = G.wr = 0, G.wn = 0;
    sk_empty(G.bb);
  }
  sk_empty(K.cbb);
  float box[4];
  sk_empty(box);
  const float ss = M.sc * M.v.s, va = M.v.a, sbase = K.step * (1.15f - 0.82f * K.grain);
  const bool land = M.look == SFL_LAND;
  SkDot *dots = (SkDot *)K.rec;
  SkSpot *spots = (SkSpot *)K.rec;
  int nr = 0, nfly = 0;
  const uint8_t *mf = K.mf;
  for (int i = 0; i < K.hi; i++) {
#ifdef SK_PRELOAD
    if (K.nfly_last && !(i & 31) && i + 32 < K.hi && Cache_DCache_Preload_Done()) Cache_Start_DCache_Preload((uint32_t)&K.p[i + 32], 32 * sizeof(SkP), 0);
#endif
    if (!mf[i]) continue;
    if (mf[i] == 1 && !fc_calm) {  // (still on its place: drawn only while one of its elements is not sharp)
      const int s0 = K.ms[i], d0 = K.md[i];
      if ((s0 >= 0 && K.g[s0].sh >= 0.999f) || (d0 >= 0 && K.g[d0].sh >= 0.999f)) continue;
    }
    SkP &p = K.p[i];
    if (!p.used) continue;
    if (fc_calm) sk_land1(K, p, i);
    else sk_step(M, K, p, i, dt);
    if (!p.used) continue;
    if (p.fl) moving = true, nfly += p.fl == 2;
    float left = 0;  // (its way still to go, px)
    if (p.fl) {
      const float ex = p.tx - p.x, ey = p.ty - p.y, ee = ex * ex + ey * ey;
      left = ee > 0.0001f ? ee * sf_rsqrt(ee) : 0;
    }
    if (p.dest >= 0 && !p.leave && K.g[p.dest].dir > 0) {  // (its element: how much of its carriers' way is left)
      SkG &D = K.g[p.dest];
      D.ws += p.fl == 1 ? left : p.d0, D.wr += left, D.wn++;
    }
    if (p.fl == 1 && M.t < p.t0 && p.a <= 0.002f) continue;  // (hidden: rides inside its host until it sets off)
    const float vis = (1 - (p.src >= 0 ? K.g[p.src].sh : 0)) * (1 - (p.dest >= 0 ? K.g[p.dest].sh : 0));
    const float a = p.a * vis * va;
    if (a < 0.008f) continue;
    const float X = sf_vx(M, p.x), Y = sf_vy(M, p.y);
    float b0, b1, b2, b3;
    if (land) {
      const float r = p.r * ss;
      int k = (int)((r - 0.7f) * 5 + 0.5f);
      k = k < 0 ? 0 : k >= SK_NK ? SK_NK - 1 : k;
      SkDot &d = dots[nr];
      d.x4 = (int16_t)halo_floor(X * 4), d.y4 = (int16_t)halo_floor(Y * 4), d.k = (uint8_t)k, d.a = (uint8_t)(a >= 1 ? 255 : a * 255);
      d.r = p.c.r, d.g = p.c.g, d.b = p.c.b;
      b0 = X - r - 2, b1 = Y - r - 2, b2 = X + r + 2, b3 = Y + r + 2;
      K.rb[nr][0] = (int16_t)halo_floor(b0), K.rb[nr][1] = (int16_t)halo_floor(b1), K.rb[nr][2] = (int16_t)b2, K.rb[nr][3] = (int16_t)b3, nr++;
    } else {
      // its blur: widest in flight; still, and as it gets to its place, as narrow as the cloud stays smooth (0.7 of a
      // cell) — it narrows over the last third of its way as its element sharpens (Focus's soft copy does the same)
      const float melt = sk_melt(p), sp = (fabsf(p.vx) + fabsf(p.vy)) * 0.002f;
      const float sR = K.step * 0.7f, sF = sbase * (1 + 0.4f * melt) + (sp < 2 ? sp : 2);
      float f = 0;
      if (p.fl == 2) {
        const float g1 = sf_smooth(0, 0.25f, p.tau), g2 = sf_smooth(0, 0.35f, left * sf_rcp(p.d0 > 4 ? p.d0 : 4));
        f = g1 < g2 ? g1 : g2;
      }
      float sig = (sR + (sF > sR ? sF - sR : 0) * f) * ss;
      sig = sig < 2.2f ? 2.2f : sig;  // (the 4 px grid)
      const float inv = 10 * sf_rcp(sig * sig), R5 = 2.53f * sig;  // (64 table steps over e^0 .. e^−3.2: d² / (2σ²) × 20)
      SkSpot &q = spots[nr++];
      q.X = X, q.Y = Y, q.inv = inv;
      q.x0 = (int16_t)halo_floor(X - R5), q.y0 = (int16_t)halo_floor(Y - R5), q.x1 = (int16_t)(X + R5 + 1), q.y1 = (int16_t)(Y + R5 + 1);
      // its light kept whatever σ: the sums of its columns' and rows' weights on its grid (node i at 4i + 2, or — wide —
      // 8i + 2: a quarter of the nodes to fill, the 4 px grid made from it)
      const int gs = sig >= 4.5f ? 8 : 4, gb = gs == 8 ? 3 : 2;
      float sx = 0, sy = 0;
      for (int k = (q.x0 + gs - 3) >> gb, k1 = (q.x1 - 2) >> gb; k <= k1; k++) { const float d = gs * k + 2 - X, t = d * d * inv; if (t < 64) sx += sk_g8[(int)t]; }
      for (int k = (q.y0 + gs - 3) >> gb, k1 = (q.y1 - 2) >> gb; k <= k1; k++) { const float d = gs * k + 2 - Y, t = d * d * inv; if (t < 64) sy += sk_g8[(int)t]; }
      if (sx <= 0 || sy <= 0) { nr--; continue; }
      q.wide = gs == 8;
      q.amp = 255 * p.w * a * ss * ss * (255.0f * 255.0f) / (gs * gs) * sf_rcp(sx * sy);  // (a node holds gs² px)
      // (its light boosted as a melted one's all the way, not by its melt: the boost fading with the melt dimmed the cloud
      // before the sharp letters came in — dark, then a flash; the user saw it on the watch, 28 Nov 2026)
      q.r5 = p.c.r >> 3, q.g6 = p.c.g >> 2, q.b5 = p.c.b >> 3, q.m8 = 255;
      b0 = q.x0 - 2, b1 = q.y0 - 2, b2 = q.x1 + 2, b3 = q.y1 + 2;
      K.rb[nr - 1][0] = q.x0, K.rb[nr - 1][1] = q.y0, K.rb[nr - 1][2] = q.x1, K.rb[nr - 1][3] = q.y1;
    }
    sk_grow(box, b0, b1, b2, b3);
    if (p.fl || vis > 0.002f) sk_grow(p.dest >= 0 ? K.g[p.dest].bb : p.src >= 0 ? K.g[p.src].bb : K.cbb, b0, b1, b2, b3);
  }
  K.nrec = nr;
  for (int g = 0; g < SK_G; g++) {  // the coming ones: how sharp next frame (sharp in over the last tenth of the way)
    SkG &G = K.g[g];
    if (!G.used || G.dir <= 0) continue;
    const float u = (M.t - G.t0) * K.ide;
    float s;
    if (G.wn && G.ws > G.wn) s = sf_smooth(0.88f, 1, 1 - G.wr * sf_rcp(G.ws));
    else s = u <= 0 ? 0 : sf_smooth(0.6f, 0.93f, u);  // (its carriers travel nowhere — out of nothing, in place: the clock)
    G.S = s > G.S ? s : G.S;
  }
  M.ndr = 0;
  for (int g = 0; g < SK_G; g++) {  // the sharp ones
    SkG &G = K.g[g];
    if (!G.used) continue;
    float bdx = 0, bdy = 0, bth = 0, bglow = 0;
    bool fx = false;
    if (M.bell_on && G.live && G.el.slot == SFT_BELL) fx = sf_bell_fx(M, G.el.m->ih, bdx, bdy, bth, bglow);
    if (fx) moving = true;
    float bx[4];
    sk_empty(bx);
    sk_sharp(M, G.el, G.sh * G.el.a * va, bdx, bdy, bth, bglow * va, bx);
    if (bx[2] >= bx[0]) {
      sk_grow(box, bx[0], bx[1], bx[2], bx[3]);
      if (G.dir || fx) sk_grow(G.bb, bx[0], bx[1], bx[2], bx[3]);
    }
  }
  for (int g = 0; g < SK_G; g++) {  // what changed: where it is and where it was
    SkG &G = K.g[g];
    if (!G.used) continue;
    if (G.bb[2] >= G.bb[0]) halo_damage_f(G.bb[0], G.bb[1], G.bb[2], G.bb[3]);
    if (G.pb[2] >= G.pb[0]) halo_damage_f(G.pb[0], G.pb[1], G.pb[2], G.pb[3]);
    memcpy(G.pb, G.bb, sizeof G.pb);
  }
  if (K.cbb[2] >= K.cbb[0]) halo_damage_f(K.cbb[0], K.cbb[1], K.cbb[2], K.cbb[3]);
  if (K.cpb[2] >= K.cpb[0]) halo_damage_f(K.cpb[0], K.cpb[1], K.cpb[2], K.cpb[3]);
  memcpy(K.cpb, K.cbb, sizeof K.cpb);
  if (box[2] >= box[0]) memcpy(R.box, box, sizeof box);
  else R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  const uint32_t us = micros() - t0;
  K.us_frame += us, K.us_frame_max = us > K.us_frame_max ? us : K.us_frame_max, K.n_frames++, K.nfly_now = nfly, K.us_now = us;
  K.nfly_last = nfly;
  K.fly_max = (uint32_t)nfly > K.fly_max ? nfly : K.fly_max, K.rec_max = (uint32_t)nr > K.rec_max ? nr : K.rec_max;
  return moving;
}
static void sf_bench(SfRun &M);
static void sf_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  SfRun *Mp = R.sf;
  if (!Mp) return;
  SfRun &M = *Mp;
  const uint32_t now = halo_ms(), t0 = micros();
  float dt = M.ms ? (now - M.ms) / 1000.0f : 0;
  dt = dt < 0 ? 0 : dt > 0.05f ? 0.05f : dt;
  M.ms = now, M.frame++;
  if (M.us_n) M.draw_frame_max = M.draw_last > M.draw_frame_max ? M.draw_last : M.draw_frame_max;
  M.draw_last = M.draw_us, M.draw_us = 0;
  M.v = v, M.v.a *= a;
  if (M.v.a <= 0 && M.box[2] < M.box[0] && M.seen) {  // (hidden, and nothing of it on screen)
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1, M.ndr = 0, M.vh = 0;
    return;
  }
#ifdef HALO_ROUND
  M.sc = L.k * (HALO_W / 560.0f);
#else
  M.sc = L.k * fminf(HALO_W / SF_W, HALO_H / SF_H);
#endif
  if (M.sc <= 0) M.sc = 1;
  M.cx = CX + L.dx, M.cy = CY + L.dy;
  R.ax = M.cx, R.ay = M.cy;
  sf_settings(M, L);
  if (!M.seen) {  // (the first face condenses where it stands)
    M.seen = true;
    SfOpt o = sf_opt(0, true);
    sf_show(M, L, SFS_FACE, 0, nullptr, o);
  }
  sf_commands(M, L);
  if (sf_cmd_bench) sf_cmd_bench = false, sf_bench(M);
  struct tm tm;
  sf_now(tm);
  if (tm.tm_hour * 60 + tm.tm_min != M.minute) {  // (a minute: the face again, in place — a digit into its digit)
    const bool first = M.minute < 0;
    M.minute = tm.tm_hour * 60 + tm.tm_min;
    if (!first && M.scr == SFS_FACE) {
      SfOpt o = sf_opt();
      o.local = true;
      sf_show(M, L, SFS_FACE, 0, nullptr, o);
    }
  }
  bool moving = false;
  const bool carriers = sf_carry(M.look) && M.sk;  // (Glow, Landing: its own frame — steps, records, sharp ones, damage)
  if (carriers) moving = sk_frame(M, R, dt);
  for (int c = 0; c < SF_PIECES && !carriers; c++) {
    SfPiece &P = M.pc[c];
    if (!P.used) continue;
    if (fc_calm) sf_land(P);
    else sf_step(M, P, dt);
    if (P.used && P.dying && P.tau >= 1) P.used = false;  // (gone into its neighbour)
    if (P.used && !sf_settled(P)) moving = true;
  }
  if (sf_cmd_trace) {
    sf_cmd_trace = false;
    if (!sf_tr) sf_tr = (SfTr *)heap_caps_malloc(160 * sizeof(SfTr), MALLOC_CAP_SPIRAM);
    if (sf_tr) sf_tr_n = 0, sf_tr_t0 = now;
  }
  float tr_d = 0, tr_tau = 1;
  int tr_mv = 0;
  for (int c = 0; c < SF_PIECES && !carriers; c++) {
    SfPiece &P = M.pc[c];
    if (!P.used) continue;
    const float d = fabsf(P.x - P.lx) + fabsf(P.y - P.ly);
    if (d > tr_d) tr_d = d;
    if (!sf_settled(P)) tr_mv++, tr_tau = P.tau < tr_tau ? P.tau : tr_tau;
    P.lx = P.x, P.ly = P.y;
  }
  if (M.after) {  // the next step waits for the picture: every piece landed, then as long as it should be seen
    if (moving) M.after_at = -1;
    else if (M.after_at < 0) M.after_at = M.t;
    else if (M.t - M.after_at >= M.after_wait) {
      const int w = M.after;
      M.after = 0;
      if (w == 1 && M.scr == SFS_DONE) sf_delete(M, L, 0);
    }
  }
  if (M.home_at > 0 && M.t >= M.home_at) {  // "no notifications" seen: the face again, as a swipe up from below would
    if (halo_finger.down) M.home_at = M.t + 0.3f;  // (not under a finger)
    else {
      M.home_at = 0;
      if (M.scr == SFS_EMPTY) M.at_set = true, M.atx = SF_CX, M.aty = SF_H - 60, sf_up(M, L), M.at_set = false;
    }
  }
  M.t += dt;
  // (a float's seconds lose their fractions over days awake, and after 4.8 of them the clock stood: taken back while
  // nothing waits for it; a power of two — the ages stay exact)
  if (M.t >= 4096 && !moving && !M.after && M.home_at <= 0 && !(M.sk && M.sk->ring_at > 0)) M.t -= 4096, M.bell_t0 -= 4096;
  M.calm = moving ? 0 : M.calm + 1;
  if (M.calm > 20 && !M.after) sf_prewarm(M, L);  // (one screen a still frame)
  // what each piece draws; what changed is damaged (where it was and where it is)
  uint32_t vh = 2166136261u;
  for (const float f : {M.v.x, M.v.y, M.v.s, M.v.a, M.cx, M.cy, M.sc}) vh = (vh ^ fc_fbits(f)) * 16777619u;
  const bool whole = vh != M.vh;
  M.vh = vh;
  if (!carriers) M.ndr = 0;
  float n0 = 1e9f, m0 = 1e9f, n1 = -1e9f, m1 = -1e9f;
  for (int c = 0; c < SF_PIECES && !carriers; c++) {
    SfPiece &P = M.pc[c];
    if (!P.used) {
      if (P.pbb[2] >= P.pbb[0]) halo_damage_f(P.pbb[0], P.pbb[1], P.pbb[2], P.pbb[3]), P.pbb[0] = 0, P.pbb[2] = -1;
      continue;
    }
    sf_draws(M, P);
    const bool act = !sf_settled(P) || P.dying || P.fxon;
    if (act || P.was || whole) {
      if (P.bb[2] >= P.bb[0]) halo_damage_f(P.bb[0], P.bb[1], P.bb[2], P.bb[3]);
      if (P.pbb[2] >= P.pbb[0]) halo_damage_f(P.pbb[0], P.pbb[1], P.pbb[2], P.pbb[3]);
    }
    P.was = act;
    memcpy(P.pbb, P.bb, sizeof P.bb);
    if (P.bb[2] >= P.bb[0]) n0 = fminf(n0, P.bb[0]), m0 = fminf(m0, P.bb[1]), n1 = fmaxf(n1, P.bb[2]), m1 = fmaxf(m1, P.bb[3]);
  }
  if (carriers) {}  // (sk_frame set the layer's box)
  else if (n1 >= n0) R.box[0] = n0, R.box[1] = m0, R.box[2] = n1, R.box[3] = m1;
  else R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  if (sf_tr_n >= 0 && sf_tr) {
    int soft = 0;
    for (int k = 0; k < M.ndr; k++) soft += M.dr[k].mode != 0;
    SfTr &T = sf_tr[sf_tr_n++];
    T.ms = (uint16_t)(now - sf_tr_t0), T.dt = (uint16_t)(dt * 1000 + 0.5f), T.d = tr_d, T.moving = (uint8_t)tr_mv, T.soft = (uint8_t)soft;
    T.tau = tr_tau, T.draw = M.draw_last;
    if (carriers) {  // (Glow, Landing: flying, drawn records, this frame's µs: carriers' frame / a screen's matching)
      SkRun &K = *M.sk;
      T.moving = (uint8_t)(K.nfly_now > 255 ? 255 : K.nfly_now), T.soft = (uint8_t)(K.nrec / 8 > 255 ? 255 : K.nrec / 8);
      T.d = K.us_now / 1000.0f, T.tau = K.us_apply_now / 1000.0f, K.us_apply_now = 0;
    }
    if (sf_tr_n == 160) {
      Serial.printf("shift trace: ms dt | moved px | moving | tau | soft | draw µs (the frame before)\n");
      for (int k = 0; k < 160; k++) {
        const SfTr &q = sf_tr[k];
        if (k && !q.moving && !sf_tr[k - 1].moving && q.d == 0 && q.soft == 0 && k + 1 < 160 && !sf_tr[k + 1].moving) continue;  // (still)
        Serial.printf("shift trace %4u %2u | %6.2f | %2u | %.3f | %2u | %lu\n", q.ms, q.dt, q.d, q.moving, q.tau, q.soft, (unsigned long)q.draw);
      }
      sf_tr_n = -1;
    }
  }
  if (whole && M.box[2] >= M.box[0]) halo_damage_f(M.box[0], M.box[1], M.box[2], M.box[3]);
  memcpy(M.box, R.box, sizeof M.box);
  const uint32_t us = micros() - t0;
  M.us_lay += us, M.us_lay_max = us > M.us_lay_max ? us : M.us_lay_max, M.us_n++;
  if (sf_cmd_stat) {
    sf_cmd_stat = false;
    static const char *const SCR[] = {"face", "note", "menu", "done", "gone", "empty"};
    int np = 0, nm = 0;
    size_t bytes = 0;
    for (int c = 0; c < SF_PIECES; c++) np += M.pc[c].used, nm += M.pc[c].used && !sf_settled(M.pc[c]);
    for (int k = 0; k < M.nmask; k++) {
      const SfMask *m = M.masks[k];
      for (int q = 0; q < m->nl; q++) bytes += (size_t)m->mip[q].w * m->mip[q].h;
    }
    Serial.printf("shift: %s, %s, tempo %d; %d pieces (%d moving), %d draws; %d masks (%u KB), made %lu (the slowest %lu µs)\n",
                  SF_LOOK_NAMES[M.look], SCR[M.scr], M.tempo, np, nm, M.ndr, M.nmask, (unsigned)(bytes / 1024),
                  (unsigned long)M.nbuilt, (unsigned long)M.built_us_max);
    Serial.printf("shift: layout µs mean/max %lu/%lu; draw µs a frame (both cores' bands) max %lu; grid nodes %lu "
                  "since the last stat (%lu frames)\n",
                  (unsigned long)(M.us_lay / (M.us_n ? M.us_n : 1)), (unsigned long)M.us_lay_max, (unsigned long)M.draw_frame_max,
                  (unsigned long)sf_cmd_cells, (unsigned long)M.us_n);
    if (M.sk) {
      SkRun &K = *M.sk;
      int nc = 0, ng = 0;
      for (int k = 0; k < K.hi; k++) nc += K.p[k].used;
      for (int g = 0; g < SK_G; g++) ng += K.g[g].used;
      Serial.printf("shift: carriers %d (pool %d), elements %d; the most flying %lu, drawn %lu; frame µs mean/max %lu/%lu; "
                    "a screen's matching µs max %lu (sampling %lu, letting go %lu since the last stat); grain %.2f (spots every %d px)\n",
                    nc, SK_MAX, ng, (unsigned long)K.fly_max, (unsigned long)K.rec_max,
                    (unsigned long)(K.us_frame / (K.n_frames ? K.n_frames : 1)), (unsigned long)K.us_frame_max,
                    (unsigned long)K.us_apply_max, (unsigned long)K.us_sample, (unsigned long)K.us_free, K.grain, K.step);
      K.us_frame = K.us_frame_max = K.n_frames = K.us_apply_max = K.fly_max = K.rec_max = K.us_sample = K.us_free = 0;
    }
    Serial.printf("shift: internal heap %u free; PSRAM %u free; field buffers %s\n",
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
                  sf_buf_in ? "internal" : "PSRAM");
    Serial.printf("shift: blocks: solid %lu, flat %lu, edge %lu, dropped %lu\n", (unsigned long)(sf_n_kind[0][0] + sf_n_kind[1][0]),
                  (unsigned long)(sf_n_kind[0][1] + sf_n_kind[1][1]), (unsigned long)(sf_n_kind[0][2] + sf_n_kind[1][2]),
                  (unsigned long)(sf_n_kind[0][3] + sf_n_kind[1][3]));
    memset(sf_n_kind, 0, sizeof sf_n_kind);
    Serial.printf("shift: drawing µs since the last stat (both cores): grids %lu, pixels %lu (%lu blocks), still text %lu\n",
                  (unsigned long)(sf_t_fill[0] + sf_t_fill[1]), (unsigned long)(sf_t_comp[0] + sf_t_comp[1]),
                  (unsigned long)(sf_n_blocks[0] + sf_n_blocks[1]), (unsigned long)(sf_t_blit[0] + sf_t_blit[1]));
    memset(sf_t_fill, 0, sizeof sf_t_fill), memset(sf_t_comp, 0, sizeof sf_t_comp), memset(sf_t_blit, 0, sizeof sf_t_blit);
    memset(sf_n_blocks, 0, sizeof sf_n_blocks);
    M.us_lay = M.us_lay_max = M.us_n = M.draw_frame_max = 0, M.built_us_max = 0, M.nbuilt = 0, sf_cmd_cells = 0;
  }
}

// ================= Drawing =================
// What moves is never read pixel by pixel: each soft layer is read once a node of a coarse grid — every 2 px while it
// is nearly sharp (level 1, 2 × 2 px of blur at least), every 4 px once blurred (level ≥ 2); the 4 px grid is spread
// onto the 2 px one, and the 2 px one is read back four pixels a node with fixed weights (the pixels sit at ¼ and ¾).
// Liquid: a threshold, its edge a pixel soft by the field's slope; a 2 × 2 block far from any edge is skipped (or, deep
// inside, filled). Whole numbers in the reads (a mip's byte, its weights 0..255). A band is drawn in pieces of
// SF_RW × SF_RH (each core its own scratch)
static inline int sf_b8(const SfMip &p, int fx, int fy) {  // a mip at 1/256 of its pixels (centres at whole ones): 0..255
  const int x0 = fx >> 8, y0 = fy >> 8;
  if ((unsigned)x0 >= (unsigned)(p.w - 1) || (unsigned)y0 >= (unsigned)(p.h - 1)) return 0;
  const int ax = fx & 255, ay = fy & 255;
  const uint8_t *d = p.d + y0 * p.w + x0;
  const int t = (d[0] << 8) + (d[1] - d[0]) * ax, b = (d[p.w] << 8) + (d[p.w + 1] - d[p.w]) * ax;
  return ((t << 8) + (b - t) * ay) >> 16;
}
// at rest: the mask as it is, whole pixels (as Halo draws text)
// a 565 colour (its parts too) onto a pixel: as it is on black, added (saturating) elsewhere
static inline void sf_px(uint16_t *p, uint16_t c, int R, int G, int B) {
  if (!*p) { *p = c; return; }
  const uint32_t v = (uint16_t)HALO_PX(*p);
  R += v >> 11, G += (v >> 5) & 63, B += v & 31;
  *p = (uint16_t)HALO_PX((uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B)));
}
static HALO_HOT void sf_blit(const SfDraw &D, int x0, int y0, int x1, int y1) {
  const SfMip &Z = D.m->mip[0];
  const int ax = D.ix > x0 ? D.ix : x0, bx = D.ix + Z.w - 1 < x1 ? D.ix + Z.w - 1 : x1;
  const int ay = D.iy > y0 ? D.iy : y0, by = D.iy + Z.h - 1 < y1 ? D.iy + Z.h - 1 : y1;
  if (ax > bx || ay > by) return;
  const int kr = (int)(D.r5 * D.a * (65536.0f / 255) + 0.5f), kg = (int)(D.g6 * D.a * (65536.0f / 255) + 0.5f),
            kb = (int)(D.b5 * D.a * (65536.0f / 255) + 0.5f);
  const int bw = hb.w;
  uint16_t *const b0 = hb.buf - hb.y * bw - hb.bx;
  for (int y = ay; y <= by; y++) {
    uint16_t *row = b0 + y * bw;
    const uint8_t *src = Z.d + (y - D.iy) * Z.w - D.ix;
    for (int x = ax; x <= bx; x++) {
      const int v = src[x];
      if (!v) continue;
      const int R = (kr * v + 32768) >> 16, G = (kg * v + 32768) >> 16, B = (kb * v + 32768) >> 16;
      sf_px(row + x, (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B)), R, G, B);
    }
  }
}
// still but turned (the bell ringing) or off by less than a pixel: its level 0 read smoothly, pixel by pixel (a small
// mask — the bell is ~50 × 50 px)
static HALO_HOT void sf_turn(const SfDraw &D, int x0, int y0, int x1, int y1) {
  const SfMip &Z = D.m->mip[0];
  const int ax = (int)D.x0 > x0 ? (int)D.x0 : x0, bx = (int)D.x1 < x1 ? (int)D.x1 : x1;
  const int ay = (int)D.y0 > y0 ? (int)D.y0 : y0, by = (int)D.y1 < y1 ? (int)D.y1 : y1;
  if (ax > bx || ay > by) return;
  const int kr = (int)(D.r5 * D.a * (65536.0f / 255) + 0.5f), kg = (int)(D.g6 * D.a * (65536.0f / 255) + 0.5f),
            kb = (int)(D.b5 * D.a * (65536.0f / 255) + 0.5f);
  const float hx = D.m->iw * 0.5f + 2 - 0.5f, hy = D.m->ih * 0.5f + 2 - 0.5f;  // (its middle, pixel centres at whole ones)
  const int du = (int)(D.cs * 65536 + (D.cs >= 0 ? 0.5f : -0.5f)), dv = (int)(-D.sn * 65536 + (D.sn <= 0 ? 0.5f : -0.5f));
  const int bw = hb.w;
  uint16_t *const b0 = hb.buf - hb.y * bw - hb.bx;
  for (int y = ay; y <= by; y++) {
    uint16_t *row = b0 + y * bw;
    const float dx = ax + 0.5f - D.X, dy = y + 0.5f - D.Y;
    int fu = (int)((dx * D.cs + dy * D.sn + hx) * 65536), fv = (int)((-dx * D.sn + dy * D.cs + hy) * 65536);
    for (int x = ax; x <= bx; x++, fu += du, fv += dv) {
      const int v = sf_b8(Z, fu >> 8, fv >> 8);
      if (!v) continue;
      const int R = (kr * v + 32768) >> 16, G = (kg * v + 32768) >> 16, B = (kb * v + 32768) >> 16;
      sf_px(row + x, (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B)), R, G, B);
    }
  }
}
// a soft layer into a grid: nodes every s px (node i at s·i + s/2), gi0/gj0 — the grid's first node, gw × gh. All in
// whole numbers: a node's weight w = mask (0..255) × alpha (0..256) / 256; the channels — Σ w, Σ w·r5, Σ w·g6, Σ w·b5,
// Σ w·melt (0..255)
static HALO_HOT uint32_t sf_fill(const SfDraw &D, int32_t *G, int n, int gi0, int gj0, int gw, int gh, int s) {
  int32_t *GR = G + n, *GG = GR + n, *GB = GG + n, *GM = GB + n;
  const float h = 0.5f * s;
  int i0 = (int)ceilf((D.x0 - h) / s), i1 = (int)floorf((D.x1 - h) / s), j0 = (int)ceilf((D.y0 - h) / s), j1 = (int)floorf((D.y1 - h) / s);
  i0 = i0 < gi0 ? gi0 : i0, j0 = j0 < gj0 ? gj0 : j0, i1 = i1 > gi0 + gw - 1 ? gi0 + gw - 1 : i1, j1 = j1 > gj0 + gh - 1 ? gj0 + gh - 1 : j1;
  if (i0 > i1 || j0 > j1) return 0;
  const SfMask &m = *D.m;
  const SfMip &P0 = m.mip[D.k0], &P1 = m.mip[D.k0 + 1 < m.nl ? D.k0 + 1 : D.k0];
  const float s0 = 256.0f / (1 << D.k0), hw = m.iw * 0.5f, hh = m.ih * 0.5f;
  const int fr = D.fr < 0.04f ? 0 : (int)(D.fr * 256), a8 = (int)(D.a * 256), r5 = (int)(D.r5 + 0.5f), g6 = (int)(D.g6 + 0.5f), b5 = (int)(D.b5 + 0.5f);
  const int m8 = (int)(D.melt * 255);
  const int fx0 = (int)(((s * i0 + h - D.X) * D.isx + hw) * s0) + 384, dfx = (int)(s * D.isx * s0 + 0.5f);
  if (s == 4 && D.k0 >= 3 && i1 - i0 < 22 && j1 - j0 < 22) {
    // much blurred (σ ≥ ~5 px): read every other node (8 px apart), the ones between — their neighbours' mean
    int16_t cv[12][12];
    const int ci0 = i0 >> 1, cj0 = j0 >> 1, ci1 = (i1 + 1) >> 1, cj1 = (j1 + 1) >> 1;
    const float c8 = 2 * s * D.isx * s0;
    for (int cj = cj0; cj <= cj1; cj++) {
      const int fy = (int)(((s * 2 * cj + h - D.Y) * D.isy + hh) * s0) + 384, fy1 = ((fy - 384) >> 1) + 384;
      int fx = (int)(((s * 2 * ci0 + h - D.X) * D.isx + hw) * s0) + 384;
      const int dc = (int)(c8 + 0.5f);
      for (int ci = ci0; ci <= ci1; ci++, fx += dc) {
        int v = sf_b8(P0, fx, fy);
        if (fr) v += ((sf_b8(P1, ((fx - 384) >> 1) + 384, fy1) - v) * fr) >> 8;
        cv[cj - cj0][ci - ci0] = (int16_t)(v > 0 ? (v * a8) >> 8 : 0);
      }
    }
    for (int j = j0; j <= j1; j++) {
      const int r0 = (j >> 1) - cj0, r1 = r0 + (j & 1);
      int o = (j - gj0) * gw + (i0 - gi0);
      for (int i = i0; i <= i1; i++, o++) {
        const int c0 = (i >> 1) - ci0, c1 = c0 + (i & 1);
        const int w = (cv[r0][c0] + cv[r0][c1] + cv[r1][c0] + cv[r1][c1] + 2) >> 2;
        if (w <= 0) continue;
        G[o] += w, GR[o] += w * r5, GG[o] += w * g6, GB[o] += w * b5, GM[o] += w * m8;
      }
    }
    return (uint32_t)(ci1 - ci0 + 1) * (cj1 - cj0 + 1);
  }
  for (int j = j0; j <= j1; j++) {
    const int fy = (int)(((s * j + h - D.Y) * D.isy + hh) * s0) + 384, fy1 = ((fy - 384) >> 1) + 384;
    int o = (j - gj0) * gw + (i0 - gi0), fx = fx0;
    for (int i = i0; i <= i1; i++, o++, fx += dfx) {
      int v = sf_b8(P0, fx, fy);
      if (fr) v += ((sf_b8(P1, ((fx - 384) >> 1) + 384, fy1) - v) * fr) >> 8;  // (fr 0 — one level)
      if (v <= 0) continue;
      const int w = (v * a8) >> 8;
      G[o] += w, GR[o] += w * r5, GG[o] += w * g6, GB[o] += w * b5, GM[o] += w * m8;
    }
  }
  return (uint32_t)(i1 - i0 + 1) * (j1 - j0 + 1);
}
// A grid back to pixels: a block between four nodes (S px apart; node i at S·i + S/2) holds S × S pixels, each a fixed
// blend of the four (in (2S)²ths). Per block: its colour, melt, slope, threshold (the floats — once a block); per
// pixel: whole numbers. A block under 2 % is skipped; deep inside a drop — filled
template <int S>
static HALO_HOT void sf_compose(const int32_t *F, int stride, int gw, int gi0, int gj0, int bi0, int bi1, int bj0, int bj1, bool liquid,
                              int x0, int y0, int x1, int y1, uint32_t &nb) {
  const int32_t *FR = F + stride, *FG = FR + stride, *FB = FG + stride, *FM = FB + stride;
  constexpr int D2 = 2 * S;
  uint32_t nbl = 0;
  for (int j = bj0; j <= bj1; j++) {
    const int py0 = S * j + S / 2;
    const int ya = py0 < y0 ? y0 - py0 : 0, yb = py0 + S - 1 > y1 ? y1 - py0 : S - 1;  // (its rows inside the piece)
    if (ya > yb) continue;
    for (int i = bi0; i <= bi1; i++) {
      const int o = (j - gj0) * gw + (i - gi0);
      const int f00 = F[o], f10 = F[o + 1], f01 = F[o + gw], f11 = F[o + gw + 1];
      int fmax = f00 > f10 ? f00 : f10, fmin = f00 < f10 ? f00 : f10;
      fmax = fmax > f01 ? fmax : f01, fmax = fmax > f11 ? fmax : f11, fmin = fmin < f01 ? fmin : f01, fmin = fmin < f11 ? fmin : f11;
      if (fmax < (liquid ? 13 : 5)) continue;  // (under 5 % (liquid), 2 % (focus): not seen — the blur's long tail)
      nbl++;
      const int px0 = S * i + S / 2;
      const int xa = px0 < x0 ? x0 - px0 : 0, xb = px0 + S - 1 > x1 ? x1 - px0 : S - 1;
      if (xa > xb) continue;
      const int dxs = f10 - f00 + f11 - f01, dys = f01 - f00 + f11 - f10;
      const int gl1 = ((dxs < 0 ? -dxs : dxs) + (dys < 0 ? -dys : dys)) / D2;  // (the slope a px, at most)
      const int fs = f00 + f10 + f01 + f11;
      const uint32_t rfs = (1u << 16) / (uint32_t)fs;  // (one division a block; sums × it stay under 2^32)
      int cr = (int)(((uint32_t)(FR[o] + FR[o + 1] + FR[o + gw] + FR[o + gw + 1]) * rfs) >> 13);  // (565 units × 8)
      int cg = (int)(((uint32_t)(FG[o] + FG[o + 1] + FG[o + gw] + FG[o + gw + 1]) * rfs) >> 13);
      int cb = (int)(((uint32_t)(FB[o] + FB[o + 1] + FB[o + gw] + FB[o + gw + 1]) * rfs) >> 13);
      bool solid = fmin >= 255 + gl1 * S;  // (all of it at full light, whatever the melt)
      int th = 0, kq = 0, mw = 256, gain = 256;
      if (!solid) {
        const int m8 = (int)(((uint32_t)((FM[o] + FM[o + 1] + FM[o + gw] + FM[o + gw + 1]) >> 6) * rfs) >> 10);
        if (liquid) {
          // (always a drop's edge — the stand blended in the plain picture at a low melt: soft for a moment at the end)
          th = 128 - ((92 * m8) >> 8), mw = 256;
          if (mw > 252 && fmax + gl1 * S < th) { sf_n_kind[xPortGetCoreID() & 1][3]++; continue; }  // (no pixel of it near the edge)
          solid = mw > 252 && fmin > th + 77 + gl1 * S;   // (deep inside a drop: the colour as it is)
          if (!solid) {
            // the slope (F a px × D2): the longer side and ⅜ of the shorter — within 4 % of its length
            const int ax_ = dxs < 0 ? -dxs : dxs, ay_ = dys < 0 ? -dys : dys;
            int g8 = (ax_ > ay_ ? ax_ + ((3 * ay_) >> 3) : ay_ + ((3 * ax_) >> 3));
            g8 = g8 < D2 ? D2 : g8;  // (at least 1 F a px)
            const int rg = (1 << 16) / g8;  // (65536 / slope, in px a D2-th of F)
            kq = rg * D2;
            if (mw > 2) {  // (a drop is thicker in the middle — a darker rim; a glint on the edges facing up-left)
              const int dc = (fs >> 2) - th;  // (the middle's light over the threshold)
              const int lum = 256 - ((mw * sf_rim[dc < 0 ? 0 : dc > 77 ? 77 : dc]) >> 8);
              cr = (cr * lum) >> 8, cg = (cg * lum) >> 8, cb = (cb * lum) >> 8;
              const int d = ((dxs * 115 + dys * 228) * rg) >> 16;  // (how much it faces up-left, 0..256)
              const int in = (dc * kq) >> 8;                         // (px inside × 256)
              if (d > 0 && in > -384) {
                const int e = 256 - (in > 0 ? (in > 1536 ? 256 : in / 6) : 0), dd = (d * d) >> 8, ee = (e * e) >> 8;
                const int sp = (((141 * mw) >> 8) * ((dd * ee) >> 8)) >> 8;  // (0.55 × melt × d² × e², 0..256)
                cr += (248 * sp) >> 8, cg += (504 * sp) >> 8, cb += (248 * sp) >> 8;
              }
            }
            // every 2 × 2 square of it inside the drop, or every one outside: one colour, or nothing
            if (mw > 252) {
              if (128 + (((fmin - th) * kq) >> 9) >= 256) solid = true;
              else if (128 + (((fmax - th) * kq) >> 9) <= 0) { sf_n_kind[xPortGetCoreID() & 1][3]++; continue; }
            }
          }
        } else {
          gain = 256 + 2 * m8;
          solid = ((fmin * gain) >> 8) >= 255;
        }
      }
      int fa_ = 256;  // (a flat block: its alpha everywhere)
      if (!solid && fmax - fmin <= (liquid ? 5 : 10)) {  // (focus: soft everywhere — a little more is flat)
        const int f = fs >> 2;
        int a;
        if (liquid) {
          int aq = 128 + (((f - th) * kq) >> 8);
          aq = aq < 0 ? 0 : aq > 256 ? 256 : aq;
          const int ap = f > 255 ? 256 : f;
          a = ap + (((aq - ap) * mw) >> 8);
          if (kq && ((fmax - th) * kq >> 8) > -128 && ((fmin - th) * kq >> 8) < 128) a = -1;  // (the edge runs through it)
        } else {
          a = (f * gain) >> 8;
          a = a > 256 ? 256 : a;
        }
        if (a >= 0) {
          if (a < 3) continue;
          solid = true, fa_ = a;
        }
      }
      sf_n_kind[xPortGetCoreID() & 1][solid ? (fa_ == 256 ? 0 : 1) : 2]++;
      if (solid) {  // (one colour: written as it is on black, added elsewhere)
        const int R5 = (cr * fa_ + 1024) >> 11, G6 = (cg * fa_ + 1024) >> 11, B5 = (cb * fa_ + 1024) >> 11;
        const uint16_t c = (uint16_t)HALO_PX((uint16_t)((R5 > 31 ? 31 : R5) << 11 | (G6 > 63 ? 63 : G6) << 5 | (B5 > 31 ? 31 : B5)));
        for (int yy = ya; yy <= yb; yy++) {
          uint16_t *px = halo_row(py0 + yy) + px0;
          for (int xx = xa; xx <= xb; xx++) {
            if (!px[xx]) { px[xx] = c; continue; }
            const uint32_t v = (uint16_t)HALO_PX(px[xx]);
            const int R = R5 + (v >> 11), G = G6 + ((v >> 5) & 63), B = B5 + (v & 31);
            px[xx] = (uint16_t)HALO_PX((uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B)));
          }
        }
        continue;
      }
      cr = cr > 248 ? 248 : cr, cg = cg > 504 ? 504 : cg, cb = cb > 248 ? 248 : cb;
      const bool sharp = liquid && mw > 252;  // (fully melted: the threshold alone)
      // in motion a 2 × 2 square is one value (its middle): a quarter of the work, and a 326 ppi screen does not show it
      // in flight; at rest the masks are drawn pixel by pixel
      for (int sy = 0; sy < S; sy += 2) {
        if (sy + 1 < ya || sy > yb) continue;
        for (int sx = 0; sx < S; sx += 2) {
          if (sx + 1 < xa || sx > xb) continue;
          int f;
          if (S == 2) f = fs >> 2;
          else {  // (the square's middle: ¼ or ¾ of the way, 3 : 1)
            const int wu = sx ? 3 : 1, wv = sy ? 3 : 1;
            f = (f00 * (4 - wu) * (4 - wv) + f10 * wu * (4 - wv) + f01 * (4 - wu) * wv + f11 * wu * wv + 8) >> 4;
          }
          int a;
          if (liquid) {
            int aq = 128 + (((f - th) * kq) >> 9);  // (its cover: a square 2 px wide, the edge a pixel from its middle)
            aq = aq < 0 ? 0 : aq > 256 ? 256 : aq;
            if (sharp) a = aq;
            else {
              const int ap = f > 255 ? 256 : f;
              a = ap + (((aq - ap) * mw) >> 8);
            }
          } else {
            a = (f * gain) >> 8;
            a = a > 256 ? 256 : a;
          }
          if (a < 3) continue;
          const int R = (cr * a + 1024) >> 11, G = (cg * a + 1024) >> 11, B = (cb * a + 1024) >> 11;
          const uint16_t c = (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B));
          for (int yy = sy; yy < sy + 2; yy++) {
            if (yy < ya || yy > yb) continue;
            uint16_t *px = halo_row(py0 + yy) + px0;
            for (int xx = sx; xx < sx + 2; xx++) {
              if (xx < xa || xx > xb) continue;
              if (!px[xx]) { px[xx] = c; continue; }
              const uint32_t v = (uint16_t)HALO_PX(px[xx]);
              const int R2 = R + (v >> 11), G2 = G + ((v >> 5) & 63), B2 = B + (v & 31);
              px[xx] = (uint16_t)HALO_PX((uint16_t)((R2 > 31 ? 31 : R2) << 11 | (G2 > 63 ? 63 : G2) << 5 | (B2 > 31 ? 31 : B2)));
            }
          }
        }
      }
    }
  }
  nb += nbl;
}
// Focus back to pixels: the light of a block — one colour where it is all at full light or flat, else its 2 × 2
// squares, each its middle's light (no threshold, no glint: its own copy of the loop — the liquid's branches cost it
// registers and time)
template <int S>
static HALO_HOT void sf_focus_px(const int32_t *F, int stride, int gw, int gi0, int gj0, int bi0, int bi1, int bj0, int bj1,
                                 int x0, int y0, int x1, int y1, uint32_t &nb) {
  const int32_t *FR = F + stride, *FG = FR + stride, *FB = FG + stride, *FM = FB + stride;
  const int bw = hb.w;
  uint16_t *const b0 = hb.buf - hb.y * bw - hb.bx;
  uint32_t nbl = 0;
  for (int j = bj0; j <= bj1; j++) {
    const int py0 = S * j + S / 2, ya = py0 < y0 ? y0 - py0 : 0, yb = py0 + S - 1 > y1 ? y1 - py0 : S - 1;
    if (ya > yb) continue;
    for (int i = bi0; i <= bi1; i++) {
      const int o = (j - gj0) * gw + (i - gi0);
      const int f00 = F[o], f10 = F[o + 1], f01 = F[o + gw], f11 = F[o + gw + 1];
      int fmax = f00 > f10 ? f00 : f10, fmin = f00 < f10 ? f00 : f10;
      fmax = fmax > f01 ? fmax : f01, fmax = fmax > f11 ? fmax : f11, fmin = fmin < f01 ? fmin : f01, fmin = fmin < f11 ? fmin : f11;
      if (fmax < 5) continue;
      nbl++;
      const int px0 = S * i + S / 2, xa = px0 < x0 ? x0 - px0 : 0, xb = px0 + S - 1 > x1 ? x1 - px0 : S - 1;
      if (xa > xb) continue;
      const int fs = f00 + f10 + f01 + f11;
      const uint32_t rfs = (1u << 16) / (uint32_t)fs;
      const int cr = (int)(((uint32_t)(FR[o] + FR[o + 1] + FR[o + gw] + FR[o + gw + 1]) * rfs) >> 13);
      const int cg = (int)(((uint32_t)(FG[o] + FG[o + 1] + FG[o + gw] + FG[o + gw + 1]) * rfs) >> 13);
      const int cb = (int)(((uint32_t)(FB[o] + FB[o + 1] + FB[o + gw] + FB[o + gw + 1]) * rfs) >> 13);
      const int m8 = (int)(((uint32_t)((FM[o] + FM[o + 1] + FM[o + gw] + FM[o + gw + 1]) >> 6) * rfs) >> 10);
      const int gain = 256 + 2 * (m8 > 255 ? 255 : m8);
      uint16_t *const top = b0 + py0 * bw + px0;
      if (((fmin * gain) >> 8) >= 255 || fmax - fmin <= 10) {  // (one colour for the block)
        int a = ((fmin * gain) >> 8) >= 255 ? 256 : (((fs >> 2) * gain) >> 8);
        a = a > 256 ? 256 : a;
        if (a < 3) continue;
        const int R = (cr * a + 1024) >> 11, G = (cg * a + 1024) >> 11, B = (cb * a + 1024) >> 11;
        const uint16_t c = (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B));
        for (int yy = ya; yy <= yb; yy++)
          for (int xx = xa; xx <= xb; xx++) sf_px(top + yy * bw + xx, c, R, G, B);
        sf_n_kind[xPortGetCoreID() & 1][1]++;
        continue;
      }
      sf_n_kind[xPortGetCoreID() & 1][2]++;
      const bool whole = xa == 0 && xb == S - 1 && ya == 0 && yb == S - 1;
      for (int sy = 0; sy < S; sy += 2)
        for (int sx = 0; sx < S; sx += 2) {
          int f;
          if (S == 2) f = fs >> 2;
          else {  // (the square's middle: ¼ or ¾ of the way, 3 : 1)
            const int wu = sx ? 3 : 1, wv = sy ? 3 : 1;
            f = (f00 * (4 - wu) * (4 - wv) + f10 * wu * (4 - wv) + f01 * (4 - wu) * wv + f11 * wu * wv + 8) >> 4;
          }
          int a = (f * gain) >> 8;
          a = a > 256 ? 256 : a;
          if (a < 3) continue;
          const int R = (cr * a + 1024) >> 11, G = (cg * a + 1024) >> 11, B = (cb * a + 1024) >> 11;
          const uint16_t c = (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B));
          uint16_t *const q = top + sy * bw + sx;
          if (whole) {
            sf_px(q, c, R, G, B), sf_px(q + 1, c, R, G, B), sf_px(q + bw, c, R, G, B), sf_px(q + bw + 1, c, R, G, B);
            continue;
          }
          for (int yy = sy; yy < sy + 2; yy++)
            for (int xx = sx; xx < sx + 2; xx++)
              if (yy >= ya && yy <= yb && xx >= xa && xx <= xb) sf_px(top + yy * bw + xx, c, R, G, B);
        }
    }
  }
  nb += nbl;
}
// Glow: a soft spot into the 4 px grid (node i at 4i + 2): a gaussian is a column's weight × a row's (e^−t, t from a
// table of 64 steps to 3.2, 0..255), so a node is one product; whole numbers out (a node's weight as sf_fill's: 255 —
// full light; amp — sk_frame's, its light kept whatever σ)
template <int S>
static HALO_HOT uint32_t sk_splat(const SkSpot &s, int32_t *G, int n, int gi0, int gj0, int gw, int gh) {
  int32_t *GR = G + n, *GG = GR + n, *GB = GG + n, *GM = GB + n;
  constexpr int B = S == 8 ? 3 : 2;
  int i0 = (s.x0 + S - 3) >> B, i1 = (s.x1 - 2) >> B, j0 = (s.y0 + S - 3) >> B, j1 = (s.y1 - 2) >> B;
  i0 = i0 < gi0 ? gi0 : i0, j0 = j0 < gj0 ? gj0 : j0, i1 = i1 > gi0 + gw - 1 ? gi0 + gw - 1 : i1, j1 = j1 > gj0 + gh - 1 ? gj0 + gh - 1 : j1;
  if (i0 > i1 || j0 > j1 || i1 - i0 >= 32) return 0;
  uint8_t gx[32];
  for (int i = i0; i <= i1; i++) {
    const float d = S * i + 2 - s.X, t = d * d * s.inv;
    gx[i - i0] = t < 64 ? sk_g8[(int)t] : 0;
  }
  const int r5 = s.r5, g6 = s.g6, b5 = s.b5, m8 = s.m8;
  const float a16 = s.amp * (4096.0f / (255.0f * 255.0f));
  for (int j = j0; j <= j1; j++) {
    const float d = S * j + 2 - s.Y, t = d * d * s.inv;
    if (t >= 64) continue;
    const int ra = (int)(a16 * sk_g8[(int)t]);  // (the row's: amp × gy × 4080 — a node: × gx >> 20)
    if (ra <= 0) continue;
    int o = (j - gj0) * gw + (i0 - gi0);
    for (int i = 0; i <= i1 - i0; i++, o++) {
      const int w = (ra * gx[i]) >> 12;
      if (w <= 0) continue;
      G[o] += w, GR[o] += w * r5, GG[o] += w * g6, GB[o] += w * b5, GM[o] += w * m8;
    }
  }
  return (uint32_t)(i1 - i0 + 1) * (j1 - j0 + 1);
}
// Landing: a dot (flow.h's fw_stamp: its light added into the band, saturating)
static inline __attribute__((always_inline)) void sk_stamp(const SkRun &K, const SkDot &d) {
  const int ix = d.x4 >> 2, iy = d.y4 >> 2;
  const SkStamp &s = K.stamps[(d.k * 4 + (d.y4 & 3)) * 4 + (d.x4 & 3)];
  const uint32_t cr = (uint32_t)d.r * d.a * 31 / 255, cg = (uint32_t)d.g * d.a * 63 / 255, cb = (uint32_t)d.b * d.a * 31 / 255;
  const int y0 = hb.y, y1 = hb.y + hb.rows - 1;
  for (int r = 0; r < s.nr; r++) {
    const SkStampRow &w = s.row[r];
    const int yy = iy + w.dr;
    if (yy < y0 || yy > y1) continue;
    int c0 = ix + w.c0, c1 = c0 + w.n - 1, j0 = 0;
    if (c0 < hb.x0) j0 = hb.x0 - c0, c0 = hb.x0;
    if (c1 > hb.x1) c1 = hb.x1;
    uint16_t *px = halo_row(yy);
    for (int x = c0, j = j0; x <= c1; x++, j++) {
      const uint32_t lv = w.lv[j];
      const uint32_t v = (uint16_t)HALO_PX(px[x]);
      uint32_t R5 = (v >> 11) + ((cr * lv + 32768) >> 16), G6 = ((v >> 5) & 63) + ((cg * lv + 32768) >> 16), B5 = (v & 31) + ((cb * lv + 32768) >> 16);
      R5 = R5 > 31 ? 31 : R5, G6 = G6 > 63 ? 63 : G6, B5 = B5 > 31 ? 31 : B5;
      px[x] = (uint16_t)HALO_PX((uint16_t)(R5 << 11 | G6 << 5 | B5));
    }
  }
}
// One piece of a band: its grids, then its pixels (Glow: its spots — bl, the band's, nsp of them — into the 4 px grid)
static HALO_HOT void sf_piece(const SfRun &M, int32_t *buf, int x0, int y0, int x1, int y1, int core, const int16_t *bl = nullptr, int nsp = 0) {
  const uint32_t tp = micros();
  // the 2 px grid: block i covers pixels 2i + 1, 2i + 2 (its nodes i, i + 1)
  const int hi0 = (x0 - 1) >> 1, hi1 = ((x1 - 1) >> 1) + 1, hj0 = (y0 - 1) >> 1, hj1 = ((y1 - 1) >> 1) + 1;
  const int hw = hi1 - hi0 + 1, hh = hj1 - hj0 + 1, hn = hw * hh;
  // the 4 px grid: what the 2 px nodes between hi0 and hi1 read (node 2i + 1 lies at (2i − 1) / 4 of the 4 px grid)
  const int qi0 = (2 * hi0 - 1) >> 2, qi1 = ((2 * hi1 - 1) >> 2) + 1, qj0 = (2 * hj0 - 1) >> 2, qj1 = ((2 * hj1 - 1) >> 2) + 1;
  const int qw = qi1 - qi0 + 1, qh = qj1 - qj0 + 1, qn = qw * qh;
  if (hn > SF_HN || qn > SF_QN) return;
  int32_t *H = buf, *Q = buf + 5 * SF_HN;
  bool anyh = false, anyq = false;
  auto clear = [&](int32_t *G, int stride, int n) { for (int c = 0; c < 5; c++) memset(G + c * stride, 0, n * sizeof(int32_t)); };
  uint32_t cells = 0;
  for (int k = 0; k < M.ndr; k++) {
    const SfDraw &D = M.dr[k];
    if (D.mode == 0 || D.mode == 3 || D.x1 < x0 - 4 || D.x0 > x1 + 4 || D.y1 < y0 - 4 || D.y0 > y1 + 4) continue;
    if (D.mode == 1) {
      if (!anyh) clear(H, SF_HN, hn), anyh = true;
      cells += sf_fill(D, H, SF_HN, hi0, hj0, hw, hh, 2);
    } else {
      if (!anyq) clear(Q, SF_QN, qn), anyq = true;
      cells += sf_fill(D, Q, SF_QN, qi0, qj0, qw, qh, 4);
    }
  }
  if (nsp) {  // Glow's spots: the narrow ones into the 4 px grid, the wide ones into the 8 px one — then spread onto it
    const SkSpot *sp = (const SkSpot *)M.sk->rec;
    int32_t *E = Q + 5 * SF_QN;
    const int ei0 = qi0 >> 1, ei1 = (qi1 + 1) >> 1, ej0 = qj0 >> 1, ej1 = (qj1 + 1) >> 1, ew = ei1 - ei0 + 1, eh = ej1 - ej0 + 1;
    bool anye = false;
    const int16_t(*rb)[4] = M.sk->rb;
    for (int q = 0; q < nsp; q++) {
      const int16_t *b = rb[bl[q]];
      if (b[2] < x0 - 8 || b[0] > x1 + 8 || b[3] < y0 - 8 || b[1] > y1 + 8) continue;
      const SkSpot &d = sp[bl[q]];
      if (!anyq) clear(Q, SF_QN, qn), anyq = true;
      if (d.wide && ew * eh <= SF_EN) {
        if (!anye) clear(E, SF_EN, ew * eh), anye = true;
        cells += sk_splat<8>(d, E, SF_EN, ei0, ej0, ew, eh);
      } else cells += sk_splat<4>(d, Q, SF_QN, qi0, qj0, qw, qh);
    }
    if (anye)  // (a 4 px node: an 8 px one, or the mean of its two or four)
      for (int j = qj0; j <= qj1; j++) {
        const int l = (j >> 1) - ej0, fy = j & 1;
        if (l < 0 || l + fy >= eh) continue;
        for (int i = qi0; i <= qi1; i++) {
          const int k = (i >> 1) - ei0, fx = i & 1;
          if (k < 0 || k + fx >= ew) continue;
          const int e = l * ew + k, o = (j - qj0) * qw + (i - qi0);
          if (!(E[e] | (fx ? E[e + 1] : 0) | (fy ? E[e + ew] : 0) | (fx && fy ? E[e + ew + 1] : 0))) continue;
          for (int c = 0; c < 5; c++) {
            const int32_t *EC = E + c * SF_EN;
            int v = EC[e];
            if (fx && fy) v = (v + EC[e + 1] + EC[e + ew] + EC[e + ew + 1] + 2) >> 2;
            else if (fx) v = (v + EC[e + 1] + 1) >> 1;
            else if (fy) v = (v + EC[e + ew] + 1) >> 1;
            Q[c * SF_QN + o] += v;
          }
        }
      }
  }
  sf_cmd_cells += cells;
  if (!anyh && !anyq) { sf_t_fill[core] += micros() - tp; return; }
  if (anyh && anyq)  // the 4 px grid onto the 2 px one (a 2 px node sits at ¼ or ¾ between two 4 px ones: weights in 16ths)
    for (int j = hj0; j <= hj1; j++) {
      const int t = 2 * j - 1, oy = (t >> 2) - qj0, wy = (t & 3) * 4;  // (t & 3: 1 or 3 — 4 or 12 sixteenths)
      if (oy < 0 || oy + 1 >= qh) continue;
      for (int i = hi0; i <= hi1; i++) {
        const int u = 2 * i - 1, ox = (u >> 2) - qi0;
        if (ox < 0 || ox + 1 >= qw) continue;
        const int q = oy * qw + ox;
        if (!(Q[q] | Q[q + 1] | Q[q + qw] | Q[q + qw + 1])) continue;
        const int wx = (u & 3) * 4, w00 = (16 - wx) * (16 - wy), w10 = wx * (16 - wy), w01 = (16 - wx) * wy, w11 = wx * wy;  // (256ths)
        const int o = (j - hj0) * hw + (i - hi0);
        for (int c = 0; c < 5; c++) {
          const int32_t *QC = Q + c * SF_QN;
          H[c * SF_HN + o] += (QC[q] * w00 + QC[q + 1] * w10 + QC[q + qw] * w01 + QC[q + qw + 1] * w11) >> 8;
        }
      }
    }
  const bool liquid = M.look == SFL_LIQUID;
  const uint32_t tc = micros();
  sf_t_fill[core] += tc - tp;
  uint32_t nb = 0;
  if (!liquid) {
    if (anyh) sf_focus_px<2>(H, SF_HN, hw, hi0, hj0, hi0, hi1 - 1, hj0, hj1 - 1, x0, y0, x1, y1, nb);
    else sf_focus_px<4>(Q, SF_QN, qw, qi0, qj0, (x0 - 2) >> 2, (x1 - 2) >> 2, (y0 - 2) >> 2, (y1 - 2) >> 2, x0, y0, x1, y1, nb);
  } else if (anyh) sf_compose<2>(H, SF_HN, hw, hi0, hj0, hi0, hi1 - 1, hj0, hj1 - 1, liquid, x0, y0, x1, y1, nb);
  else sf_compose<4>(Q, SF_QN, qw, qi0, qj0, (x0 - 2) >> 2, (x1 - 2) >> 2, (y0 - 2) >> 2, (y1 - 2) >> 2, liquid, x0, y0, x1, y1, nb);
  sf_t_comp[core] += micros() - tc, sf_n_blocks[core] += nb;
}
// shift bench: one band piece (64 × 40, the middle of the screen) drawn 20 times in the frame task, on its own: the
// biggest mask read into the 2 px grid, then into the 4 px one — cycles a cell, a block (no other core, no Halo)
static void sf_bench(SfRun &M) {
#ifndef __EMSCRIPTEN__
  SfMask *mk = nullptr;
  for (int k = 0; k < M.nmask; k++) if (!mk || M.masks[k]->ih > mk->ih) mk = M.masks[k];  // (the tallest: a clock digit)
  uint16_t *tmp = (uint16_t *)heap_caps_malloc(64 * 40 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!mk || !tmp) { free(tmp); return; }
  const int ndr = M.ndr;
  const SfDraw d0 = M.dr[0];
  const HaloBand hs = hb;
  hb.buf = tmp, hb.y = 185, hb.rows = 40, hb.x0 = 219, hb.x1 = 282, hb.bx = 219, hb.w = 64;
  for (int mode = 1; mode <= 2; mode++) {
    SfDraw &D = M.dr[0];
    D = {};
    D.m = mk, D.X = 251, D.Y = 205, D.isx = D.isy = 1, D.a = 1, D.melt = 0.6f, D.r5 = 31, D.g6 = 63, D.b5 = 31, D.mode = mode;
    D.k0 = mode, D.fr = 0.5f;
    const float reach = 2.0f * (1 << (D.k0 + 1));
    D.x0 = 251 - (mk->iw * 0.5f + reach), D.x1 = 251 + (mk->iw * 0.5f + reach), D.y0 = 205 - (mk->ih * 0.5f + reach), D.y1 = 205 + (mk->ih * 0.5f + reach);
    M.ndr = 1;
    for (int look = 0; look < 2; look++) {
      const int lk = M.look;
      M.look = look;
      sf_t_fill[1] = sf_t_comp[1] = sf_n_blocks[1] = 0, sf_cmd_cells = 0;
      const uint32_t c0 = esp_cpu_get_cycle_count();
      for (int r = 0; r < 20; r++) memset(tmp, 0, 64 * 40 * 2), sf_piece(M, sf_buf[1], 219, 185, 282, 224, 1);
      const uint32_t c1 = esp_cpu_get_cycle_count();
      Serial.printf("shift bench: mask %dx%d, grid %s, %s: %lu cycles a piece; %lu cells, %lu blocks a piece; grids %lu µs, pixels %lu µs (20 pieces); %lu cycles a block\n",
                    mk->iw, mk->ih, mode == 1 ? "2 px" : "4 px", look ? "focus" : "liquid", (unsigned long)((c1 - c0) / 20),
                    (unsigned long)(sf_cmd_cells / 20), (unsigned long)(sf_n_blocks[1] / 20), (unsigned long)sf_t_fill[1], (unsigned long)sf_t_comp[1],
                    (unsigned long)(sf_n_blocks[1] ? (uint64_t)sf_t_comp[1] * 240 / sf_n_blocks[1] : 0));
      M.look = lk;
    }
  }
  hb = hs, M.ndr = ndr, M.dr[0] = d0;
  free(tmp);
#endif
}
static void sf_draw(const FaceScreen &S, int i) {
  SfRun *Mp = S.run[i].sf;
  if (!Mp || Mp->v.a <= 0) return;
  SfRun &M = *Mp;
  const SkRun *K = sf_carry(M.look) ? M.sk : nullptr;
  const int nrec = K ? K->nrec : 0;
  if (!M.ndr && !nrec) return;
  const uint32_t t0 = micros();
  const int x0 = hb.x0, x1 = hb.x1, y0 = hb.y, y1 = hb.y + hb.rows - 1;
  bool soft = false;
  const int core = xPortGetCoreID() & 1;
  for (int k = 0; k < M.ndr; k++) {  // what stands still: as it is
    const SfDraw &D = M.dr[k];
    if (D.x1 < x0 || D.x0 > x1 + 1 || D.y1 < y0 || D.y0 > y1 + 1) continue;
    if (D.mode == 0) sf_blit(D, x0, y0, x1, y1);
    else if (D.mode == 3) sf_turn(D, x0, y0, x1, y1);
    else soft = true;
  }
  sf_t_blit[core] += micros() - t0;
  int16_t *bl = nullptr;
  int nsp = 0;
  if (nrec && M.look == SFL_GLOW) {  // Glow: the spots of this band
    bl = K->band[core];
    const int16_t(*rb)[4] = K->rb;
    for (int r = 0; r < nrec; r++) {
      const int16_t *b = rb[r];
      if (b[2] < x0 - 8 || b[0] > x1 + 8 || b[3] < y0 - 8 || b[1] > y1 + 8) continue;
      bl[nsp++] = (int16_t)r;
    }
    soft = soft || nsp;
  }
  if (soft) {  // what moves: piece by piece of the band
    int32_t *buf = sf_buf[xPortGetCoreID() & 1];
    for (int ry = y0; ry <= y1; ry += SF_RH)
      for (int rx = x0; rx <= x1; rx += SF_RW) {
        const int rx1 = rx + SF_RW - 1 < x1 ? rx + SF_RW - 1 : x1, ry1 = ry + SF_RH - 1 < y1 ? ry + SF_RH - 1 : y1;
        bool hit = false;
        for (int k = 0; k < M.ndr && !hit; k++) {
          const SfDraw &D = M.dr[k];
          hit = D.mode && D.mode != 3 && D.x1 >= rx - 4 && D.x0 <= rx1 + 4 && D.y1 >= ry - 4 && D.y0 <= ry1 + 4;
        }
        for (int q = 0; q < nsp && !hit; q++) {
          const int16_t *b = K->rb[bl[q]];
          hit = b[2] >= rx - 8 && b[0] <= rx1 + 8 && b[3] >= ry - 8 && b[1] <= ry1 + 8;
        }
        if (hit) sf_piece(M, buf, rx, ry, rx1, ry1, core, bl, nsp);
      }
  }
  if (nrec && M.look == SFL_LAND) {  // Landing: the dots of this band
    const SkDot *dt = (const SkDot *)K->rec;
    const int16_t(*rb)[4] = K->rb;
    for (int r = 0; r < nrec; r++) {
      const int16_t *b = rb[r];
      if (b[2] < x0 || b[0] > x1 || b[3] < y0 || b[1] > y1) continue;
      sk_stamp(*K, dt[r]);
    }
  }
  M.draw_us += micros() - t0;  // (both cores add theirs)
}

// The finger, while the face screen is shown and still: a swipe (not from an edge — the shade's) — down, up, sideways;
// a tap; held 450 ms on a notification — its buttons. On the face a swipe up is left to Halo
static void sf_input(const FaceScreen &S) {
  HaloFinger &f = halo_finger;
  for (int i = S.n - 1; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    SfRun *M = S.run[i].sf;
    if (L.kind != FL_SHIFT || L.hidden || !M || !M->seen) continue;
    if (!halo_nav_on_face() || halo_nav_over() || fc_calm) {
      M->claimed = M->held = false;
      return;
    }
    const float sc = M->sc > 0 ? M->sc : 1;
    const float x = SF_CX + (f.x - M->cx) / sc, y = SF_CY + (f.y - M->cy) / sc;
    const float x0 = SF_CX + (f.x0 - M->cx) / sc, y0 = SF_CY + (f.y0 - M->cy) / sc;
    if (f.drag_start && f.edge == HALO_EDGE_NONE && !(M->scr == SFS_FACE && !f.horiz && f.y < f.y0) && halo_finger_claim(M))
      M->claimed = true;
    if (f.down && !f.dragging && !f.owner && !M->held && M->scr == SFS_NOTE && halo_ms() - f.t0 > 450 &&
        fabsf(x - x0) + fabsf(y - y0) < 14)
      M->held = true, M->atx = x0, M->aty = y0, M->at_set = true, sf_hold(*M, L), M->at_set = false;
    if (f.released && M->claimed) {
      M->claimed = false;
      if (!M->held) {
        const float dx = x - x0, dy = y - y0;
        M->atx = x0, M->aty = y0, M->at_set = true;
        if (f.horiz) {
          if (fabsf(dx) > 40 || fabsf(f.vx) > 400) sf_side(*M, L, dx < 0 ? 1 : -1);
        } else if (fabsf(dy) > 40 || fabsf(f.vy) > 400)
          dy > 0 ? sf_down(*M, L) : sf_up(*M, L);
        M->at_set = false;
      }
    }
    if (f.tap && !f.owner && !M->held) M->atx = x0, M->aty = y0, M->at_set = true, sf_tapped(*M, L, x0, y0), M->at_set = false;
    if (!f.down) M->held = false, M->claimed = false;
    return;
  }
}
// shift liquid · focus · glow · land · focus2 · down · up · left (right to left) · right · tap · hold · refill · stat
static void sf_command(const char *a) {
  while (*a == ' ') a++;
  if (!strcmp(a, "stat")) { sf_cmd_stat = true; return; }
  if (!strcmp(a, "bench")) { sf_cmd_bench = true; return; }
  if (!strcmp(a, "trace")) { sf_cmd_trace = true; return; }
  if (!strcmp(a, "liquid")) sf_cmd_look = 0;
  else if (!strcmp(a, "focus")) sf_cmd_look = 1;
  else if (!strcmp(a, "glow")) sf_cmd_look = 2;
  else if (!strcmp(a, "land")) sf_cmd_look = 3;
  else if (!strcmp(a, "focus2")) sf_cmd_look = 4;
  else if (!strcmp(a, "refill")) sf_cmd_refill = true;
  else if (!strcmp(a, "down")) sf_cmd_gesture = 1;
  else if (!strcmp(a, "up")) sf_cmd_gesture = 2;
  else if (!strcmp(a, "left")) sf_cmd_gesture = 3;
  else if (!strcmp(a, "right")) sf_cmd_gesture = 4;
  else if (!strcmp(a, "tap")) sf_cmd_gesture = 5;
  else if (!strcmp(a, "hold")) sf_cmd_gesture = 6;
  else return;
  sf_cmd_seq++;
}
#pragma GCC pop_options
