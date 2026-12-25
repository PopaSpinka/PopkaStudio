// wfglyph.h — watch faces of dots, strips and glyphs (Home → Presets, 24 Dec 2026): the pieces of the fourteen faces the
// user picked from web/mockups/watch206-faces-nothing.html (the 2.06 held wide, in the spirit of Nothing Phone's back:
// numbers 2, 6, 8, 12, 15, 16, 19, 25, 28, 29, 38–41), every one a layer of its own — to put together another face from.
// They are more parts of the same layer kind (wface.h: FL_WFACE, which — p2, from WF_DOTTIME on), read the same numbers
// (wf_now: the clock, the weather there is, the power chip's battery) and stand still in Always On (fc_calm). The battery
// is never a number here: a strip, squares, stars, an arc.
//   Clock       WF_DOTTIME the time in dots, WF_TALLTIME in tall dots, WF_THINTIME in thin digits; WF_COIL a charging coil,
//               its hands — glares on its turns; WF_ARROWS a field of arrows, the time of the bright ones; WF_STARCLOCK
//               constellations; WF_ORBITS a planet with the hour, one with the minutes; WF_HANDS two capsules; WF_TILETIME
//   Date        WF_DOTLINE in dots, WF_TEXTDATE in letters, WF_RIMWEEK the week along the glass, WF_DISCDATE, WF_MONTH
//   Weather     WF_DOTSKY a picture of dots and the degrees, WF_LINESKY of strips, WF_TILESKY, WF_DISCDEG
//   Battery     WF_SLASHBAT, WF_SQBAT, WF_RIMBAT, WF_RINGBAT, WF_PLANETBAT, WF_STARBAT, WF_ORBBAT, WF_RIMDOTS, WF_TILEBAT;
//               and wface.h's own strips WF_DTGLYPH (no letters in it: five of the faces have it, without wface.h's fonts)
//   Decor       WF_RIMHOURS 24 zones of the day along the glass, WF_HILL the day as 48 bars, WF_DAYRIM the day round the
//               glass, WF_SECONDS, WF_RIBBON a scale of hours under a needle, WF_ORBSUN; WF_PLANET, WF_NIGHTSKY behind
// The layer's own choices: p3 — what of it is shown (0 — all) + 16 × its line (0 — by its middle, 1 — from its left, 2 —
// up to its right) + 64 (its dots square) + 128 (a black plate behind it); p — its own number (WF_DOTSKY: the degrees'
// size to the picture's, %; WF_DTGLYPH: how long). studio.py wface_numbers writes them, engine.js the same.
//
// How it draws: up to a thousand dots and strips are no Halo items (~150 bytes each) but a list of 12-byte shapes in the
// part's own pixels (PSRAM). The list is made again only when what it shows changes (gf_make); the view — a transition,
// Always On's zoom, a size being dragged — moves it whole at drawing. A new list is laid against the one shown and only
// the shapes that differ are drawn again. A strip at any angle, a dot, a square-ended piece of a ring: gf_px_* below,
// into the band (docs/dot-engine.md: no divisions, no sqrtf per pixel). Included from wface.h (WF_GLYPHS).
#include "wfglyph_data.h"

#ifdef HALO_GLASS_R
#define GF_GLASS ((float)HALO_GLASS_R)
#else
#define GF_GLASS 114.0f
#endif
#define GF_TAU (2 * HALO_PI)
#define GF_CHUNK 16  // shapes with a box of their own: a band skips them all at once

enum : uint8_t {
  GF_DOT,   // x, y; w — its radius
  GF_CAP,   // a strip with round ends: the ends' middles x, y — u, v; w — half as thick
  GF_GLOW,  // the same, a piece of a line: over another piece of it the brighter stays (no knots at the joints)
  GF_BOX,   // x, y; u, v — half its sides; w — the corners
  GF_SEG    // a piece of a ring (GfList.ring its radius) with square ends: x, y — the ring's middle; u — v from where to
            // where (radians × 4096 from 3 o'clock, clockwise), less than a quarter; w — half as thick
};
struct GfShape {
  int16_t x, y, u, v, w;  // px × 16 from the part's middle, at size 1
  uint8_t kind, col;
};
struct GfBox { int16_t x0, y0, x1, y1; };
// A shape's colour: 0 … 64 — so much of the ink; or one of these
enum : uint8_t { GFC_INK = 64, GFC_DIM, GFC_ACC, GFC_ACC2 /* a blink's dark half */, GFC_BAT, GFC_TRACK, GFC_BLACK, GFC_N };
struct GfList {
  GfShape *s;
  GfBox *box;  // of every GF_CHUNK shapes
  int16_t n, cap;
  bool made, shown, over, loose;  // (loose: shapes far from each other move — each is drawn again by itself)
  uint32_t sig, inks;             // what it was made of; its colours
  float ox, oy, sc, ring;
  int A;                          // 256, or how opaque it lies over another screen
  float b[4];                     // where it is on the screen
  uint16_t pal[GFC_N];
};

// ---------- Drawing: into the band of this core ----------
#pragma GCC push_options
#pragma GCC optimize("O3", "fast-math")
struct GfInk { uint16_t c; int r5, g6, b5, A; };
static inline void gf_put(uint16_t *p, const GfInk &P, float cov) {
  if (cov >= 1 && P.A >= 256) *p = P.c;
  else halo_blend(p, P.r5, P.g6, P.b5, (int)((cov < 1 ? cov : 1) * P.A));
}
static inline void gf_glow(uint16_t *p, const GfInk &P, float cov) {
  const int a = (int)((cov < 1 ? cov : 1) * P.A);
  const uint32_t v = HALO_PX(*p);
  int R = v >> 11, G = (v >> 5) & 63, B = v & 31;
  const int r = (P.r5 * a + 128) >> 8, g = (P.g6 * a + 128) >> 8, b = (P.b5 * a + 128) >> 8;
  if (r > R) R = r;
  if (g > G) G = g;
  if (b > B) B = b;
  *p = HALO_PX((R << 11) | (G << 5) | B);
}
static inline int gf_top(float y) { const int v = halo_floor(y); return v > hb.y ? v : hb.y; }
static inline int gf_bottom(float y) { const int v = halo_floor(y), e = hb.y + hb.rows - 1; return v < e ? v : e; }
static inline int gf_left(float x) { const int v = halo_floor(x); return v > hb.x0 ? v : hb.x0; }
static inline int gf_right(float x) { const int v = halo_floor(x); return v < hb.x1 ? v : hb.x1; }

// q — 0.5 / r: the distance to the edge without a root (exact in the band where it matters)
static void gf_px_dot(float cx, float cy, float r, float q, const GfInk &P) {
  const int y0 = gf_top(cy - r), y1 = gf_bottom(cy + r), x0 = gf_left(cx - r), x1 = gf_right(cx + r);
  for (int y = y0; y <= y1; y++) {
    const float dy = y + 0.5f - cy, e = (r * r - dy * dy) * q + 0.5f;
    if (e <= 0) continue;
    uint16_t *row = halo_row(y);
    float dx = x0 + 0.5f - cx;
    for (int x = x0; x <= x1; x++, dx += 1) {
      const float cov = e - dx * dx * q;
      if (cov > 0) gf_put(row + x, P, cov);
    }
  }
}
// Where the row at height py cuts a strip R thick to each side: from lo to hi (nothing — as they came)
struct GfAxis { float ax, ay, bx, by, ux, uy, k; bool flat; };  // its ends, its direction, k — x per y along it (not a flat one's)
static inline void gf_cut(const GfAxis &S, float py, float R, float &lo, float &hi) {
  const float da = py - S.ay, db = py - S.by, ha = R * R - da * da, hb_ = R * R - db * db;
  if (ha > 0) {
    const float h = halo_sqrt(ha);
    if (S.ax - h < lo) lo = S.ax - h;
    if (S.ax + h > hi) hi = S.ax + h;
  }
  if (hb_ > 0) {
    const float h = halo_sqrt(hb_);
    if (S.bx - h < lo) lo = S.bx - h;
    if (S.bx + h > hi) hi = S.bx + h;
  }
  if (S.flat) return;
  for (int side = -1; side <= 1; side += 2) {  // its two long sides
    const float ox = -S.uy * R * side, oy = S.ux * R * side, ta = da - oy, tb = db - oy;
    if (ta * tb > 0) continue;
    const float x = S.ax + ox + ta * S.k;
    if (x < lo) lo = x;
    if (x > hi) hi = x;
  }
}
static void gf_px_cap(float ax, float ay, float bx, float by, float r, float q, const GfInk &P, bool glow) {
  const float dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy, len = halo_sqrt(len2);
  if (len < 0.05f && !glow) return gf_px_dot(ax, ay, r, q, P);
  const float inv = len < 0.05f ? 0 : len / len2;  // (one division a strip)
  GfAxis S = {ax, ay, bx, by, dx * inv, dy * inv, 0, true};
  if (S.uy > 1e-3f || S.uy < -1e-3f) S.k = dx / dy, S.flat = false;
  const int y0 = gf_top((ay < by ? ay : by) - r), y1 = gf_bottom((ay > by ? ay : by) + r);
  const float r2 = r * r;
  const bool solid = r > 2.5f && !glow;
  for (int y = y0; y <= y1; y++) {
    const float py = y + 0.5f;
    float lo = 1e6f, hi = -1e6f;
    gf_cut(S, py, r + 0.5f, lo, hi);
    if (hi <= lo) continue;
    const int xa = gf_left(lo), xb = gf_right(hi);
    if (xa > xb) continue;
    int xi0 = xb + 1, xi1 = xb;  // (whole pixels inside: one span)
    if (solid) {
      float li = 1e6f, ri = -1e6f;
      gf_cut(S, py, r - 0.5f, li, ri);
      if (ri > li) {
        xi0 = -halo_floor(0.5f - li), xi1 = halo_floor(ri - 0.5f);
        if (xi0 < xa) xi0 = xa;
        if (xi1 > xb) xi1 = xb;
      }
    }
    uint16_t *row = halo_row(y);
    const float ey = py - ay;
    for (int x = xa; x <= xb; x++) {
      if (x == xi0 && xi0 <= xi1) {
        if (P.A >= 256) halo_span(row, xi0, xi1, P.c);
        else for (int i = xi0; i <= xi1; i++) halo_blend(row + i, P.r5, P.g6, P.b5, P.A);
        x = xi1;
        continue;
      }
      const float ex = x + 0.5f - ax, t = ex * S.ux + ey * S.uy;
      float cov;
      if (t <= 0) cov = (r2 - ex * ex - ey * ey) * q + 0.5f;
      else if (t >= len) {
        const float fx = x + 0.5f - bx, fy = py - by;
        cov = (r2 - fx * fx - fy * fy) * q + 0.5f;
      } else cov = r + 0.5f - fabsf(ex * S.uy - ey * S.ux);
      if (cov <= 0) continue;
      if (glow) gf_glow(row + x, P, cov);
      else gf_put(row + x, P, cov);
    }
  }
}
static void gf_px_seg(float cx, float cy, float r, float hw, float a0, float a1, const GfInk &P) {
  const float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1), ri = r - hw, ro = r + hw;
  const float xs[4] = {c0 * ri, c0 * ro, c1 * ri, c1 * ro}, ys[4] = {s0 * ri, s0 * ro, s1 * ri, s1 * ro};
  float bx0 = xs[0], bx1 = xs[0], by0 = ys[0], by1 = ys[0];
  for (int k = 1; k < 4; k++) bx0 = fminf(bx0, xs[k]), bx1 = fmaxf(bx1, xs[k]), by0 = fminf(by0, ys[k]), by1 = fmaxf(by1, ys[k]);
  const int y0 = gf_top(cy + by0 - 1), y1 = gf_bottom(cy + by1 + 1), x0 = gf_left(cx + bx0 - 1), x1 = gf_right(cx + bx1 + 1);
  const float lo = (ri - 0.5f) * (ri - 0.5f), hi = (ro + 0.5f) * (ro + 0.5f);
  for (int y = y0; y <= y1; y++) {
    const float dy = y + 0.5f - cy;
    uint16_t *row = halo_row(y);
    for (int x = x0; x <= x1; x++) {
      const float dx = x + 0.5f - cx, d2 = dx * dx + dy * dy;
      if (d2 <= lo || d2 >= hi) continue;
      const float from = c0 * dy - s0 * dx + 0.5f, to = s1 * dx - c1 * dy + 0.5f;  // how far inside its two ends
      if (from <= 0 || to <= 0) continue;
      float cov = hw + 0.5f - fabsf(halo_sqrt(d2) - r);
      if (from < cov) cov = from;
      if (to < cov) cov = to;
      if (cov > 0) gf_put(row + x, P, cov);
    }
  }
}
static inline uint32_t gf_rgb(uint16_t c) {  // the same level of the panel for Halo's own shapes
  const uint32_t v = HALO_PX(c);
  return (v >> 11) << 19 | ((v >> 5) & 63) << 10 | (v & 31) << 3;
}
static void gf_draw(const GfList &G) {
  if (!G.shown || !G.n || !halo_hits(G.b[0], G.b[1], G.b[2], G.b[3])) return;
  const float sc = G.sc * 0.0625f, ox = G.ox, oy = G.oy, alpha = G.A * (1 / 256.0f);
  const float x0 = hb.x0 - 1.0f, x1 = hb.x1 + 2.0f, y0 = hb.y - 1.0f, y1 = hb.y + hb.rows + 1.0f;
  float q_of = -1, q = 0;  // (0.5 / radius of the last one: the next is mostly the same)
  for (int from = 0, c = 0; from < G.n; from += GF_CHUNK, c++) {
    const GfBox &B = G.box[c];
    if (ox + B.x1 * sc < x0 || ox + B.x0 * sc > x1 || oy + B.y1 * sc < y0 || oy + B.y0 * sc > y1) continue;
    const GfShape *e = G.s + (from + GF_CHUNK < G.n ? from + GF_CHUNK : G.n);
    for (const GfShape *s = G.s + from; s < e; s++) {
      const float x = ox + s->x * sc, y = oy + s->y * sc, w = s->w * sc;
      const uint16_t c = G.pal[s->col];
      const uint32_t v = HALO_PX(c);
      const GfInk P = {c, (int)(v >> 11), (int)((v >> 5) & 63), (int)(v & 31), G.A};
      if (s->kind <= GF_GLOW && w != q_of) q_of = w, q = w > 0.01f ? 0.5f / w : 0;
      switch (s->kind) {
        case GF_DOT:
          if (x + w < x0 || x - w > x1 || y + w < y0 || y - w > y1) break;
          if (w > 7) halo_circle(x, y, w, gf_rgb(c), alpha);
          else gf_px_dot(x, y, w, q, P);
          break;
        case GF_CAP:
        case GF_GLOW: {
          const float u = ox + s->u * sc, t = oy + s->v * sc;
          if ((x > u ? x : u) + w < x0 || (x < u ? x : u) - w > x1 || (y > t ? y : t) + w < y0 || (y < t ? y : t) - w > y1) break;
          gf_px_cap(x, y, u, t, w, q, P, s->kind == GF_GLOW);
          break;
        }
        case GF_BOX: {
          const float hw = s->u * sc, hh = s->v * sc;
          if (x + hw < x0 || x - hw > x1 || y + hh < y0 || y - hh > y1) break;
          halo_rrect(x - hw, y - hh, x + hw, y + hh, w, gf_rgb(c), alpha);
          break;
        }
        default:
          gf_px_seg(x, y, G.ring * G.sc, w, s->u * (1 / 4096.0f), s->v * (1 / 4096.0f), P);
      }
    }
  }
}
#pragma GCC pop_options

// ---------- The list being made (one for all parts: they are laid out one after another) ----------
static GfShape *gf_tmp;
static int gf_n, gf_room, gf_tmp_cap;
#ifdef __EMSCRIPTEN__
static int gf_lost;  // (the page's log says so when a part has more shapes than GF_SPEC gives it: tools/test_memory.py)
#endif
static float gf_ring;
static inline int16_t gf_q(float v) { return (int16_t)(v * 16 + (v < 0 ? -0.5f : 0.5f)); }
static void gf_add(uint8_t kind, float x, float y, float u, float v, float w, int col) {
  if (col <= 0) return;
  if (gf_n >= gf_room) {
#ifdef __EMSCRIPTEN__
    gf_lost++;
#endif
    return;
  }
  GfShape &s = gf_tmp[gf_n++];
  s.x = gf_q(x), s.y = gf_q(y), s.w = gf_q(w), s.kind = kind, s.col = (uint8_t)col;
  if (kind == GF_SEG) s.u = (int16_t)(u * 4096), s.v = (int16_t)(v * 4096);
  else s.u = gf_q(u), s.v = gf_q(v);
}
static inline int gf_lev(float k) { return k <= 0 ? 0 : k >= 1 ? 64 : (int)(k * 64 + 0.5f); }  // a level of the ink
static inline void gf_dot(float x, float y, float r, int col) { gf_add(GF_DOT, x, y, 0, 0, r, col); }
static inline void gf_rect(float x0, float y0, float x1, float y1, float r, int col) {
  gf_add(GF_BOX, (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, fminf(r, fminf(x1 - x0, y1 - y0) / 2), col);
}
// a strip w thick by the middles of its ends; gf_cap — its round ends stay inside its length
static inline void gf_line(float x0, float y0, float x1, float y1, float w, int col, uint8_t kind = GF_CAP) {
  gf_add(kind, x0, y0, x1, y1, w / 2, col);
}
static void gf_cap(float x0, float y0, float x1, float y1, float w, int col) {
  const float dx = x1 - x0, dy = y1 - y0, d = halo_sqrt(dx * dx + dy * dy), k = d > w ? w / 2 / d : 0.5f;
  gf_line(x0 + dx * k, y0 + dy * k, x1 - dx * k, y1 - dy * k, w, col);
}
// a dot of a picture or a letter: round, or a square with soft corners; r — its half
static inline void gf_mark(float x, float y, float r, bool sq, int col) {
  if (sq) gf_add(GF_BOX, x, y, r, r, r * 0.3f, col);
  else gf_dot(x, y, r, col);
}
static inline float gf_smooth(float a, float b, float v) {
  const float k = halo_clamp01((v - a) / (b - a));
  return k * k * (3 - 2 * k);
}
static inline float gf_wrap(float a) {  // an angle into −π … π
  while (a > HALO_PI) a -= GF_TAU;
  while (a < -HALO_PI) a += GF_TAU;
  return a;
}
static inline float gf_rnd(uint32_t i, uint32_t j) {  // 0 … 1, the same for the same pair
  uint32_t h = i * 374761393u + j * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) & 0xFFFF) * (1 / 65535.0f);
}

// ---------- Letters of dots ----------
static uint32_t gf_code(const char *&s) {  // the next letter of a UTF-8 line
  const uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  const int more = c >= 0xE0 ? 2 : 1;
  uint32_t v = c & (more == 2 ? 15 : 31);
  for (int k = 0; k < more && *s; k++) v = v << 6 | ((uint8_t)*s++ & 63);
  return v;
}
static const GfGlyph *gf_glyph(uint32_t code) {
  int lo = 0, hi = (int)(sizeof GF_57 / sizeof GF_57[0]) - 1;
  while (lo <= hi) {
    const int m = (lo + hi) / 2;
    if (GF_57[m].code == code) return &GF_57[m];
    if (GF_57[m].code < code) lo = m + 1;
    else hi = m - 1;
  }
  return nullptr;
}
static int gf_cells(const char *s) {  // how many dots wide a line is (one between its letters)
  int w = 0;
  while (*s)
    if (const GfGlyph *g = gf_glyph(gf_code(s))) w += g->w + 1;
  return w > 0 ? w - 1 : 0;
}
enum : uint8_t { GF_MID, GF_LEFT, GF_RIGHT };  // which of a line's columns stands at x: its middle, its first, its last
// A line of 5 × 7 letters: cell — from dot to dot, k — how much of it a dot takes, y — its middle row
static void gf_px(const char *s, float x, float y, float cell, float k, int al, bool sq, int col) {
  const float r = cell * k / 2, w = (gf_cells(s) - 1) * cell;
  x -= al == GF_LEFT ? 0 : al == GF_RIGHT ? w : w / 2, y -= 3 * cell;
  while (*s) {
    const GfGlyph *g = gf_glyph(gf_code(s));
    if (!g) continue;
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < g->w; i++)
        if (g->rows[j] >> (g->w - 1 - i) & 1) gf_mark(x + i * cell, y + j * cell, r, sq, col);
    x += (g->w + 1) * cell;
  }
}
// The same of tall digits, 6 × 10, two dots between them (only digits and ':')
static void gf_px_tall(const char *s, float x, float y, float cell, float k, int al, bool sq, int col) {
  int n = -2;
  for (const char *p = s; *p; p++) n += GF_610[*p == ':' ? 10 : *p - '0'][0] + 2;
  const float r = cell * k / 2, w = (n - 1) * cell;
  x -= al == GF_LEFT ? 0 : al == GF_RIGHT ? w : w / 2, y -= 4.5f * cell;
  for (; *s; s++) {
    const uint8_t *g = GF_610[*s == ':' ? 10 : *s - '0'];
    for (int j = 0; j < 10; j++)
      for (int i = 0; i < g[0]; i++)
        if (g[1 + j] >> (g[0] - 1 - i) & 1) gf_mark(x + i * cell, y + j * cell, r, sq, col);
    x += (g[0] + 2) * cell;
  }
}

// ---------- The glass ----------
static bool gf_on_glass(float x, float y, float in) {  // a point of the screen, at least in px from the glass's edge
  if (x < in || y < in || x > HALO_W - in || y > HALO_H - in) return false;
  const float dx = fmaxf(0, fmaxf(GF_GLASS - x, x - (HALO_W - GF_GLASS))), dy = fmaxf(0, fmaxf(GF_GLASS - y, y - (HALO_H - GF_GLASS)));
  return dx <= 0 || dy <= 0 || dx * dx + dy * dy <= (GF_GLASS - in) * (GF_GLASS - in);
}
// The way round the glass, in px inside its edge, clockwise from the middle of the top: a straight, a corner, …
struct GfWay {
  float r, lh, lv, la, len;  // the corner's radius, the straights, a corner's length, all of it
  explicit GfWay(float in) {
    r = GF_GLASS - in, lh = HALO_W - 2 * GF_GLASS, lv = HALO_H - 2 * GF_GLASS, la = r * (HALO_PI / 2), len = 2 * (lh + lv) + 4 * la;
  }
};
// The point at part p of the way, from the screen's middle, and which way is inwards
struct GfRim { float x, y, nx, ny; };
static GfRim gf_rim(float p, float in) {
  const GfWay way(in);
  float d = (p - halo_floor(p)) * way.len;
  const float X = HALO_W / 2.0f - in, Y = HALO_H / 2.0f - in, cx = way.lh / 2, cy = way.lv / 2;
  const float side[9] = {way.lh / 2, way.la, way.lv, way.la, way.lh, way.la, way.lv, way.la, way.lh / 2};
  int k = 0;
  while (k < 8 && d >= side[k]) d -= side[k++];
  if (k & 1) {
    const float a = (k / 2 - 1) * (HALO_PI / 2) + d / way.r, c = cosf(a), s = sinf(a);
    return {(k == 1 || k == 3 ? cx : -cx) + c * way.r, (k == 3 || k == 5 ? cy : -cy) + s * way.r, -c, -s};
  }
  switch (k) {
    case 0: return {d, -Y, 0, 1};
    case 2: return {X, d - cy, -1, 0};
    case 4: return {cx - d, Y, 0, -1};
    case 6: return {-X, cy - d, 1, 0};
    default: return {d - cx, -Y, 0, 1};
  }
}
// A strip along the way from d0 to d1 px of it (up to two rounds), w thick, its ends square
static void gf_zone(const GfWay &way, float in, float d0, float d1, float w, int col) {
  const float X = HALO_W / 2.0f - in, Y = HALO_H / 2.0f - in, cx = way.lh / 2, cy = way.lv / 2, h = w / 2;
  const float side[8] = {way.lh, way.la, way.lv, way.la, way.lh, way.la, way.lv, way.la};
  gf_ring = way.r;
  float at = -way.lh / 2;  // (the top straight begins half of it before the way does)
  for (int k = 0; at < d1; at += side[k & 7], k++) {
    float a = d0 - at, b = d1 - at;
    if (a >= side[k & 7]) continue;
    a = a > 0 ? a : 0, b = b < side[k & 7] ? b : side[k & 7];
    if (b - a < 0.02f) continue;
    switch (k & 7) {
      case 0: gf_rect(-cx + a, -Y - h, -cx + b, -Y + h, 0, col); break;
      case 2: gf_rect(X - h, -cy + a, X + h, -cy + b, 0, col); break;
      case 4: gf_rect(cx - b, Y - h, cx - a, Y + h, 0, col); break;
      case 6: gf_rect(-X - h, cy - b, -X + h, cy - a, 0, col); break;
      default: {
        const int q = (k & 7) / 2;  // the corners: right top, right bottom, left bottom, left top
        const float from = (q - 1) * (HALO_PI / 2);
        gf_add(GF_SEG, q < 2 ? cx : -cx, q == 1 || q == 2 ? cy : -cy, from + a / way.r, from + b / way.r, h, col);
      }
    }
  }
}
// n zones of the way, gap px between them; col — each one's colour
template <class F> static void gf_zones(float d0, float d1, int n, float gap, float w, F col) {
  const float in = 17, st = (d1 - d0 + gap) / n;
  const GfWay way(in);
  for (int i = 0; i < n; i++) gf_zone(way, in, d0 + i * st, d0 + i * st + st - gap, w, col(i));
}

// ---------- The sky ----------
static inline bool gf_night() { return !wf_now.day; }
// a picture of 13 × 13 dots, its middle at x, y
static void gf_pic(float x, float y, float cell, bool sq, uint32_t ms) {
  const float r = cell * (sq ? 0.42f : 0.4f), x0 = x - 6 * cell, y0 = y - 6 * cell;
  auto rows = [&](const uint16_t *m, int col, int shift = 0) {
    for (int j = 0; j < 13; j++)
      for (int i = 0; i < 13; i++)
        if (m[j] >> (12 - i) & 1) gf_mark(x0 + (i + shift) * cell, y0 + j * cell, r, sq, col);
  };
  const bool night = gf_night();
  switch (wf_now.sky) {
    case WFS_SUN:
      if (night) {
        rows(GF_MOON, 64);
        for (int s = 0; s < 5; s++) gf_mark(x0 + GF_MSTARS[s][0] * cell, y0 + GF_MSTARS[s][1] * cell, r, sq, (ms / 520 + s * 3) % 7 < 4 ? 64 : 22);
      } else {
        const bool odd = (ms / 1040) & 1;
        rows(GF_SUN[0], 64), rows(GF_SUN[1], odd ? 29 : 64), rows(GF_SUN[2], odd ? 64 : 29);
      }
      break;
    case WFS_PARTLY:
      rows(night ? GF_PNIGHT[0] : GF_PDAY[0], 64), rows(night ? GF_PNIGHT[1] : GF_PDAY[1], 29);
      break;
    case WFS_CLOUD: {  // (the far cloud drifts behind the near one)
      const int sh = (int)lroundf(sinf(ms / 1900.0f) * 0.7f);
      for (int j = 0; j < 13; j++)
        for (int i = 0; i < 13; i++) {
          const bool near = GF_CLOUDY[0][j] >> (12 - i) & 1, far = i - sh >= 0 && i - sh < 13 && (GF_CLOUDY[1][j] >> (12 - i + sh) & 1);
          if (near || far) gf_mark(x0 + i * cell, y0 + j * cell, r, sq, near ? 64 : 29);
        }
      break;
    }
    case WFS_RAIN: {
      static const uint8_t FROM[5] = {0, 3, 6, 2, 5};
      const int f = (int)(ms / 130);
      rows(GF_WETCLOUD, 64);
      for (int m = 0; m < 5; m++)
        for (int j = 8; j < 13; j++)
          if (((j - f - FROM[m]) % 4 + 4) % 4 < 2) gf_mark(x0 + (2 + m * 2) * cell, y0 + j * cell, r, sq, 64);
      break;
    }
    default: {
      const int f = (int)(ms / 520);
      rows(GF_WETCLOUD, 64);
      for (int m = 0; m < 5; m++)
        for (int o = 0; o < 2; o++) {
          const int j = 8 + (f + GF_FLAKE[m] + o * 3) % 5;
          gf_mark(x0 + (2 + m * 2 + ((f + m + j) % 4 == 0)) * cell, y0 + j * cell, r, sq, o ? 45 : 64);
        }
    }
  }
}
// the same of strips: k — half its size, w — how thick
static void gf_strips(float x, float y, float k, float w, uint32_t ms) {
  const float u = k / 12;
  auto lines = [&](const int8_t *p, int n) {
    float px = 0, py = 0;
    bool first = true;
    for (int i = 0; i + 1 < n;) {
      if (p[i] == -128) {
        first = true, i++;
        continue;
      }
      const float qx = x + p[i] * 0.1f * u, qy = y + p[i + 1] * 0.1f * u;
      if (!first) gf_line(px, py, qx, qy, w, 64, GF_GLOW);
      px = qx, py = qy, first = false, i += 2;
    }
  };
  const int ph = (int)(ms / 320);
  const bool night = gf_night();
#define GF_LINES(t) lines(t, (int)sizeof t)
  switch (wf_now.sky) {
    case WFS_SUN: night ? GF_LINES(GF_L_MOON) : GF_LINES(GF_L_SUN); break;
    case WFS_PARTLY: night ? GF_LINES(GF_L_PNIGHT) : GF_LINES(GF_L_PDAY); break;
    case WFS_CLOUD: GF_LINES(GF_L_CLOUD); break;
    case WFS_RAIN:
      GF_LINES(GF_L_WET);
      for (int i = 0; i < 3; i++) {
        const float e = (ph + i) % 3 * 0.9f, dx = x + (i * 3.9f - e * 0.35f) * u;
        gf_line(dx - 3.4f * u, y + (4.9f + e) * u, dx - 4.4f * u, y + (7.7f + e) * u, w, 64);
      }
      break;
    default:
      GF_LINES(GF_L_WET);
      for (int i = 0; i < 5; i++) {  // two rows in turn, never into one another
        const bool low = i & 1, down = ((ph >> 1) + i) & 1;
        gf_dot(x + (-4.6f + i * 2.35f) * u, y + ((low ? 8.8f : 5.4f) + (down ? (low ? 0.6f : 0.25f) : 0)) * u, w * 0.72f, 64);
      }
  }
#undef GF_LINES
}

// ---------- The parts ----------
// items — how many Halo items (letters of a baked font, tiles, long arcs), below — how many of them lie under the list,
// cap — how many shapes at most
struct GfSpec { uint8_t items, below; uint16_t cap; };
static const GfSpec GF_SPEC[WF_PARTS - WF_DOTTIME] = {
    {0, 0, 80}, {0, 0, 116}, {1, 0, 0}, {0, 0, 1040}, {0, 0, 672}, {0, 0, 80}, {0, 0, 160}, {0, 0, 8}, {1, 1, 80},  // clocks
    {0, 0, 200}, {3, 1, 0}, {0, 0, 30}, {0, 0, 120}, {1, 0, 110},                                                   // dates
    {0, 0, 180}, {2, 0, 72}, {1, 1, 110}, {0, 0, 80},                                                               // weather
    {0, 0, 4}, {0, 0, 63}, {0, 0, 30}, {2, 2, 0}, {2, 2, 0}, {0, 0, 24}, {2, 2, 0}, {0, 0, 60}, {1, 1, 8},          // battery
    {0, 0, 60}, {0, 0, 52}, {0, 0, 122}, {0, 0, 1}, {5, 5, 60}, {0, 0, 330}, {0, 0, 1160}, {0, 0, 90}};             // decor
static const GfSpec GF_STRIPS = {0, 0, 4};  // (WF_DTGLYPH)
static inline bool gf_has(int part) { return part >= WF_DOTTIME || part == WF_DTGLYPH; }  // a part drawn here
static inline const GfSpec &gf_spec(int part) { return part == WF_DTGLYPH ? GF_STRIPS : GF_SPEC[part - WF_DOTTIME]; }
static inline int gf_opt(const FaceLayer &L) { return L.p3 > 0 ? (int)(L.p3 + 0.5f) : 0; }
#define GF_SHOW(o) ((o) & 15)
#define GF_LINE(o) ((o) >> 4 & 3)
#define GF_SQ(o) (((o) >> 6 & 1) != 0)
#define GF_PLATE(o) (((o) >> 7 & 1) != 0)
static inline float gf_charge(float least) {  // how much of the battery is left, at least so much shown
  const float k = wf_now.pct < 0 ? 0 : wf_now.pct * 0.01f;
  return k > least ? k : least;
}
static inline int gf_zones_on(int n) {  // of n marks, how many are lit: at least one
  const int k = wf_now.pct < 0 ? 0 : (wf_now.pct * n + 50) / 100;
  return k > 1 ? k : 1;
}
static inline float gf_hour_hand() { return (wf_now.t.tm_hour % 12 + wf_now.t.tm_min / 60.0f) / 12 * GF_TAU; }
static inline float gf_minute_hand(float sec) { return (wf_now.t.tm_min + sec / 60) / 60 * GF_TAU; }
static void gf_clock_text(char *o, size_t n, int show) {  // "08:28", its hours, its minutes
  const int h = fc_shown_hour(wf_now.t.tm_hour), m = wf_now.t.tm_min;
  if (show == 1) snprintf(o, n, "%02d", h);
  else if (show == 2) snprintf(o, n, "%02d", m);
  else snprintf(o, n, "%02d:%02d", h, m);
}
enum : uint8_t { GFD_ALL, GFD_DAY_NUM, GFD_NUM_MON, GFD_DAY, GFD_NUM, GFD_MON };  // a date's words: FRI 28 AUG, FRI 28, 28 AUG …
static void gf_date_text(char *o, size_t n, int show) {
  const struct tm &t = wf_now.t;
  const char *d = wf_dow3(t.tm_wday % 7), *m = wf_mon3(t.tm_mon % 12);
  switch (show) {
    case GFD_DAY_NUM: snprintf(o, n, "%s %d", d, t.tm_mday); break;
    case GFD_NUM_MON: snprintf(o, n, "%d %s", t.tm_mday, m); break;
    case GFD_DAY: snprintf(o, n, "%s", d); break;
    case GFD_NUM: snprintf(o, n, "%d", t.tm_mday); break;
    case GFD_MON: snprintf(o, n, "%s", m); break;
    default: snprintf(o, n, "%s %d %s", d, t.tm_mday, m);
  }
}
// A black plate behind a line w × h (its place by al): over the stars or the planet the letters stay clear
static void gf_plate(float w, float h, int al, float pad) {
  const float x = al == GF_LEFT ? 0 : al == GF_RIGHT ? -w : -w / 2;
  gf_rect(x - pad, -h / 2 - pad * 0.7f, x + w + pad, h / 2 + pad * 0.7f, h / 2 + pad * 0.7f, GFC_BLACK);
}

// ---- clocks
static void gf_m_coil(uint32_t ms) {  // 1032 dots on the turns; near a hand they grow and glare
  const float ha = gf_hour_hand(), ma = gf_minute_hand(ms ? wf_now.sec / 5 * 5 : 0);
  for (int i = 0; i < 13; i++) {
    const float r = 34 + i * 9.5f;
    const int m = (int)(GF_TAU * r / 7.2f + 0.5f);
    const float da = GF_TAU / m, cd = cosf(da), sd = sinf(da);
    float an = (i & 1) * 0.5f * da, c = cosf(an), s = sinf(an);
    for (int o = 0; o < m; o++) {
      const float hand = r < 104 ? 1 - gf_smooth(5, 27, fabsf(gf_wrap(an - ha)) * r) : 0;
      const float min_ = 1 - gf_smooth(2, 19, fabsf(gf_wrap(an - ma)) * r), glare = hand > min_ ? hand : min_;
      const float sheen = c * 0.6967f + s * 0.7174f, own = 0.17f + 0.1f * sheen * sheen;  // (the light from two o'clock)
      gf_dot(s * r, -c * r, 2.1f + 1.5f * glare, gf_lev(glare > own ? glare : own));
      const float c2 = c * cd - s * sd;
      s = s * cd + c * sd, c = c2, an += da;
    }
  }
  gf_dot(0, 0, 9, GFC_ACC);
}
static void gf_m_arrows(const FaceLayer &L, int show, uint32_t ms) {
  char s[8];
  gf_clock_text(s, sizeof s, 0);
  uint32_t lit[7] = {};
  const int w = gf_cells(s), di = (29 - w) / 2;
  int at = 0;
  for (const char *p = s; *p;) {
    const GfGlyph *g = gf_glyph(gf_code(p));
    if (!g) continue;
    for (int j = 0; j < 7; j++) lit[j] |= (uint32_t)g->rows[j] << (w - at - g->w);
    at += g->w + 1;
  }
  const float z = 17.6f, k = L.k > 0.05f ? L.k : 1, t = (float)(ms % 6000000), a0 = HALO_PI * wf_now.part;
  const float sx = -cosf(a0) * 260, sy = 125 - sinf(a0) * 330;  // where the sun or the moon is: they look away from it
  for (int j = 0; j < 23; j++)
    for (int i = 0; i < 29; i++) {
      const float x = (i - 14) * z, y = (j - 11) * z;
      if (!gf_on_glass(CX + L.dx + x * k, CY + L.dy + y * k, 9)) continue;
      const bool on = j >= 8 && j < 15 && i >= di && i - di < w && (lit[j - 8] >> (w - 1 - i + di) & 1);
      if (!on && show == 0 && (fabsf(y - 139) < 28 || (y > -155 && y < -101 && fabsf(x) < 200))) continue;  // (room for two lines)
      float a, c, n;
      switch (wf_now.sky) {
        case WFS_RAIN: a = HALO_PI / 2 - 0.28f + 0.16f * sinf(y * 0.05f - t * (1 / 130.0f) + gf_rnd(i, 1) * 6), c = cosf(a), n = sinf(a); break;
        case WFS_SNOW: a = HALO_PI / 2 + 0.7f * sinf(y * 0.03f - t * (1 / 900.0f) + x * 0.02f), c = cosf(a), n = sinf(a); break;
        case WFS_CLOUD: a = 0.5f * sinf(x * 0.012f + y * 0.016f + t * (1 / 2600.0f)), c = cosf(a), n = sinf(a); break;
        default: {
          const float dx = x - sx, dy = y - sy, d = halo_sqrt(dx * dx + dy * dy), q = d > 0.5f ? 1 / d : 0;
          c = dx * q, n = dy * q;
        }
      }
      const float h = on ? 4 : 4.6f;
      gf_line(x - c * h, y - n * h, x + c * h, y + n * h, on ? 10 : 2.6f, on ? 64 : 13);
    }
}
static void gf_m_stars(uint32_t ms) {  // the digits: bright stars, thin lines between them; clouds go over them as a veil
  static const float X0[4] = {-205, -106, 20, 132};
  const float z = 1.88f, t = (float)(ms % 6000000);
  const uint8_t sky = wf_now.sky;
  const float cover = sky == WFS_CLOUD ? 0.32f : sky == WFS_RAIN ? 0.28f : sky == WFS_SNOW ? 0.22f : sky == WFS_PARTLY ? 0.14f : 0;
  auto veil = [&](float x, float y) {
    if (cover <= 0) return 1.0f;
    return 1 - cover * gf_smooth(-0.1f, 0.7f, sinf(x * 0.012f + t * (1 / 2600.0f)) * sinf(y * 0.021f + x * 0.004f - t * (1 / 3900.0f)));
  };
  const int h = fc_shown_hour(wf_now.t.tm_hour), digit[4] = {h / 10 % 10, h % 10, wf_now.t.tm_min / 10, wf_now.t.tm_min % 10};
  int m = 0;
  for (int q = 0; q < 4; q++) {
    const int from = GF_STAR_AT[digit[q]], to = GF_STAR_AT[digit[q] + 1];
    for (int i = from; i < to; i++) {
      const float x = X0[q] + GF_STAR[i][0] * z, y = -66 + GF_STAR[i][1] * z;
      if (i > from) {
        const float px = X0[q] + GF_STAR[i - 1][0] * z, py = -66 + GF_STAR[i - 1][1] * z;
        const float d = halo_sqrt((x - px) * (x - px) + (y - py) * (y - py)), e = d > 26 ? 12 / d : 0.5f;
        if (d > 26) gf_line(px + (x - px) * e, py + (y - py) * e, x - (x - px) * e, y - (y - py) * e, 2.2f, gf_lev(0.62f * veil((x + px) / 2, (y + py) / 2)));
      }
      bool seen = false;  // (the way comes back to a star it has)
      for (int j = from; j < i; j++) seen |= GF_STAR[j][0] == GF_STAR[i][0] && GF_STAR[j][1] == GF_STAR[i][1];
      if (seen) continue;
      m++;
      gf_dot(x, y, 5.4f + 1.9f * GF_STAR_BIG[m % 40] * (1 / 255.0f) + (ms ? 0.8f * sinf(t * (1 / 620.0f) + m * 2.4f) : 0), gf_lev(veil(x, y)));
    }
  }
}
static void gf_m_orbits(uint32_t ms) {  // round a star off the glass's left side: the hour's planet, the minutes' one
  const float cx = -285;
  auto orbit = [&](float r, float reach, float a) {
    for (int i = 0; i <= 34; i++) {
      const float u = reach * (i / 17.0f - 1);
      if (fabsf(u - a) * r > 44) gf_dot(cx + cosf(u) * r, sinf(u) * r, 1.9f, 23);
    }
  };
  const float hq = (wf_now.t.tm_hour % 12 + wf_now.t.tm_min / 60.0f) / 12, mq = (wf_now.t.tm_min + (ms ? wf_now.sec / 5 * 5 : 0) / 60.0f) / 60;
  const float a1 = (2 * hq - 1) * 0.8103f, a2 = (2 * mq - 1) * 0.4661f;  // (asin 142 / 196, asin 142 / 316)
  orbit(196, HALO_PI / 2, a1), orbit(316, 0.6690f, a2);               // (asin 196 / 316)
  const float x1 = cx + cosf(a1) * 196, y1 = sinf(a1) * 196, x2 = cx + cosf(a2) * 316, y2 = sinf(a2) * 316;
  char s[8];
  gf_clock_text(s, sizeof s, 1);
  gf_dot(x1, y1, 38, 64), gf_px(s, x1, y1, 4.4f, 0.92f, GF_MID, false, GFC_BLACK);
  gf_clock_text(s, sizeof s, 2);
  gf_dot(x2, y2, 38, 64), gf_dot(x2, y2, 33, GFC_BLACK), gf_px(s, x2, y2, 4.4f, 0.86f, GF_MID, false, 64);
  const float ma = (float)(ms % 32673) * (1 / 5200.0f);  // (a round in 32.7 s)
  gf_dot(x2 + cosf(ma) * 52, y2 + sinf(ma) * 52, 5, GFC_ACC);
}
static void gf_m_hands(uint32_t ms) {
  auto hand = [](float a, float r0, float r1, float w, int col) { gf_cap(sinf(a) * r0, -cosf(a) * r0, sinf(a) * r1, -cosf(a) * r1, w, col); };
  const float ha = gf_hour_hand(), ma = gf_minute_hand(ms ? wf_now.sec : 0);
  hand(ma, 16, 160, 28, GFC_BLACK), hand(ma, 22, 154, 16, 64);
  hand(ha, 14, 112, 46, GFC_BLACK), hand(ha, 22, 106, 33, 64);
  gf_dot(0, 0, 9, 64), gf_dot(0, 0, 4, GFC_BLACK);
}
// ---- dates
static int gf_month_at(int d, float &x, float &y) {  // where day d of this month stands; how many days the month has
  const struct tm &t = wf_now.t;
  const int yr = t.tm_year + 1900, mo = t.tm_mon % 12;
  static const uint8_t DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const int days = mo == 1 && ((yr % 4 == 0 && yr % 100 != 0) || yr % 400 == 0) ? 29 : DAYS[mo];
  const int shift = ((t.tm_wday - (t.tm_mday - 1)) % 7 + 7 + 6) % 7, rows = (shift + days + 6) / 7, q = shift + d - 1;
  x = (q % 7 - 3) * 32.0f, y = (q / 7) * 32.0f - (rows - 1) * 16.0f;
  return days;
}
static void gf_m_month() {  // the days gone lit, today red (its number — an item), the rest dim, the week from Monday
  float x, y;
  const int today = wf_now.t.tm_mday, days = gf_month_at(1, x, y);
  gf_px(wf_mon3(wf_now.t.tm_mon % 12), 0, y - 46, 3.8f, 0.8f, GF_MID, false, GFC_DIM);
  for (int d = 1; d <= days; d++) {
    gf_month_at(d, x, y);
    if (d == today) gf_dot(x, y, 15, GFC_ACC);
    else gf_dot(x, y, d < today ? 7.6f : 4.4f, d < today ? 64 : x > 48 ? 31 : 19);
  }
}
// ---- the day
static float gf_alt(float h) {  // how high the sun stands at hour h of today: 0 … 1 by day, 0 … −1 by night
  const float rise = wf_now.rise, set = wf_now.set;
  if (h >= rise && h < set) return sinf(HALO_PI * (h - rise) / (set - rise));
  const float n = h < set ? h + 24 - set : h - set;
  return -sinf(HALO_PI * n / (24 - set + rise));
}
static void gf_m_hill() {  // 48 bars of half an hour: the day above the line, the night under it; now — red
  const float st = 9.3f;
  const int now = wf_now.t.tm_hour * 2 + wf_now.t.tm_min / 30;
  for (int i = 0; i < 48; i++) {
    const float a = gf_alt((i + 0.5f) / 2), x = (i - 23.5f) * st;
    const bool up = a >= 0, past = i < now;
    const float h = up ? 8 + 92 * a : 7 - 36 * a, y0 = up ? -3 - h : 3;
    if (i == now) {
      const float y = up ? y0 - 17 : y0 + h + 17;
      gf_cap(x, y0, x, y0 + h, 6.4f, GFC_ACC);
      gf_dot(x, y, 10, 64);
      if (!wf_now.day) gf_dot(x, y, 6.3f, GFC_BLACK);  // (the sun; by night — a ring)
    } else gf_cap(x, y0, x, y0 + h, 5.4f, past ? (up ? 64 : 39) : up ? 18 : 11);
  }
}
static void gf_m_dayrim(float k) {  // the top — noon, the bottom — midnight: a strip an hour's fifth by day, a dot by night
  const int n = 120, now = (int)(wf_now.hr * n / 24);
  for (int i = 0; i < n; i++) {
    if (i == now) continue;
    const float h = (i + 0.5f) * 24 / n;
    const GfRim p = gf_rim((h - 12) / 24, 11);
    if (h >= wf_now.rise && h < wf_now.set) gf_cap(p.x, p.y, p.x + p.nx * 22 * k, p.y + p.ny * 22 * k, 5 * k, i < now ? 64 : 18);
    else gf_dot(p.x + p.nx * 11 * k, p.y + p.ny * 11 * k, 2.7f * k, i < now ? 54 : 19);
  }
  const GfRim p = gf_rim((wf_now.hr - 12) / 24, 9);
  gf_cap(p.x, p.y, p.x + p.nx * 34 * k, p.y + p.ny * 34 * k, 9 * k, GFC_ACC);
}
static float gf_tape(int q) { return (q / 12.0f - wf_now.hr) * 118; }  // where the mark of q × 5 minutes stands: 118 px an hour
static void gf_m_ribbon() {
  for (int q = (int)ceilf((wf_now.hr - 2.3f) * 12); q <= (int)((wf_now.hr + 2.3f) * 12); q++) {
    const float x = gf_tape(q), k = 1 - gf_smooth(120, 246, fabsf(x));
    const int m = (q % 12 + 12) % 12, h = ((q % 288) + 288) % 288;
    const bool day = h / 12.0f >= wf_now.rise && h / 12.0f < wf_now.set;
    const float l = (m == 0 ? 46 : m == 6 ? 34 : 22) * (day ? 1 : 0.62f);
    gf_cap(x, -l / 2, x, l / 2, m == 0 ? 6 : 4, gf_lev((m == 0 ? 1 : 0.5f) * k * (day ? 1 : 0.8f)));
  }
  gf_cap(0, -178, 0, 34, 6.5f, GFC_ACC);
}
// ---- behind
static void gf_m_orbsun(uint32_t ms) {  // half of a star of dots, slowly turning; by night it is dark
  const float turn = (float)(ms % 163363) * (1 / 26000.0f);
  for (float r = 6; r <= 130; r += 9) {
    const int m = (int)(GF_TAU * r / 9 + 0.5f) > 6 ? (int)(GF_TAU * r / 9 + 0.5f) : 6;
    const float da = GF_TAU / m, cd = cosf(da), sd = sinf(da), a0 = r * 0.3f + turn, e = r <= 96 ? 1 : 1 - (r - 96) / 40;
    float c = cosf(a0), s = sinf(a0);
    for (int i = 0; i < m; i++) {
      const float x = c * r;
      if (x >= 38) {  // (its middle is 34 px off the glass)
        if (wf_now.day) gf_dot(x - 285, s * r, r <= 96 ? 4 : 3.6f * e, r <= 96 ? 64 : gf_lev(0.8f * e));
        else if (r <= 96) gf_dot(x - 285, s * r, 3.2f, gf_lev(0.34f + 0.2f * sinf((a0 + i * da) * 5 + r)));
      }
      const float c2 = c * cd - s * sd;
      s = s * cd + c * sd, c = c2;
    }
  }
}
static void gf_m_planet(int show, uint32_t ms) {  // from an orbit: the sun on the limb, the air lit by it, today's clouds on the dark side
  const float R = 384, cy = 355, sa = wf_now.part - 0.5f, wide = wf_now.day ? 0.3f : 0.12f, size = 4.1f * (wf_now.day ? 1 : 0.7f);
  const uint32_t f = ms / 420;
  for (int i = 0; i < (int)(sizeof GF_ABOVE / sizeof GF_ABOVE[0]); i++) {
    const GfFar &p = GF_ABOVE[i];
    gf_dot(p.x - 251, p.y - 205, 0.9f + 1.5f * p.big * (1 / 255.0f), gf_lev((0.22f + 0.5f * gf_rnd(i, 13 + (f + i) % 3)) * (wf_now.day ? 0.6f : 1)));
  }
  for (int row = 0; row < 8; row++) {
    const float r = R + 13 + row * 9.5f, da = 0.025f, cd = 0.99968751628f, sd = 0.02499739591f;
    float a = -0.62f + (row & 1 ? 0.0125f : 0), c = cosf(a), s = sinf(a);
    for (; a < 0.62f; a += da) {
      const float e = (a - sa) / wide, x = s * r, y = cy - c * r;
      if (e * e < 3 && gf_on_glass(x + 251, y + 205, 6)) {
        const float near = expf(-e * e) * (1 - row / 9.0f), sz = size * near;
        if (sz > 0.7f) gf_dot(x, y, sz, gf_lev(near * 1.5f));
      }
      const float c2 = c * cd - s * sd;
      s = s * cd + c * sd, c = c2;
    }
  }
  const uint8_t sky = wf_now.sky;
  const float cover = sky == WFS_RAIN ? 0.8f : sky == WFS_CLOUD || sky == WFS_SNOW ? 0.7f : sky == WFS_PARTLY ? 0.35f : 0;
  const float t1 = (float)(ms % 565487) * (1 / 9000.0f), t2 = (float)(ms % 879646) * (1 / 14000.0f);
  for (int row = 0; row < 15; row++) {
    const float r = R - 24 - row * 10.5f, da = 0.028f, cd = 0.99960802561f, sd = 0.02799634147f;
    float a = -0.66f + (row & 1 ? 0.014f : 0), c = cosf(a), s = sinf(a);
    for (; a < 0.66f; a += da) {
      const float x = s * r, y = cy - c * r;
      const bool room = show == 0 && fabsf(y - 151) < 25 && fabsf(x) < 136;  // (for a line there; 1 — clouds all over)
      if (!room && gf_on_glass(x + 251, y + 205, 8) && sinf(a * 13 + row * 0.42f + t1) + sinf(a * 7 - row * 0.8f + t2) > 1.9f - cover * 2.4f) gf_dot(x, y, 2.4f, 13);
      const float c2 = c * cd - s * sd;
      s = s * cd + c * sd, c = c2;
    }
  }
  const float x = sinf(sa) * R, y = cy - cosf(sa) * R;
  gf_dot(x, y, wf_now.day ? 24 : 17, GFC_BLACK), gf_dot(x, y, wf_now.day ? 18 : 9, 64);
}
static void gf_m_night(uint32_t ms) {  // faint stars; under rain or snow — thirty drops or flakes on their way down
  for (int i = 0; i < (int)(sizeof GF_NIGHT / sizeof GF_NIGHT[0]); i++) {
    const GfFar &p = GF_NIGHT[i];
    const float k = p.big * (1 / 255.0f);
    gf_dot(p.x - 251, p.y - 205, 0.9f + 1.1f * k, gf_lev(0.16f + 0.3f * gf_rnd(i, (uint32_t)(ms * (1 / 1300.0f) + k * 9))));
  }
  const bool snow = wf_now.sky == WFS_SNOW;
  if (!snow && wf_now.sky != WFS_RAIN) return;
  const uint32_t every = snow ? 5200 : 1100;
  for (int i = 0; i < 30; i++) {
    float q = (float)(ms % every) / every + gf_rnd(i, 35);
    if (q >= 1) q -= 1;
    const float x = gf_rnd(i, 36) * HALO_W, y = q * HALO_H;
    gf_dot(x - HALO_W / 2.0f, y - HALO_H / 2.0f, snow ? 2.2f : 1.5f, gf_on_glass(x, y, 8) ? 1 + gf_lev(0.5f * sinf(HALO_PI * q)) : 1);
  }
}

// How a part's own motion stands at ms: a number that changes when its picture does (wface.h wf_tick)
static uint32_t gf_sky_tick(uint32_t ms) {  // (the picture of dots)
  switch (wf_now.sky) {
    case WFS_SUN: return gf_night() ? ms / 520 : (ms / 1040) & 1;
    case WFS_CLOUD: return (uint32_t)(lroundf(sinf(ms / 1900.0f) * 0.7f) + 1);
    case WFS_RAIN: return ms / 130;
    case WFS_SNOW: return ms / 520;
    default: return 0;
  }
}
static uint32_t gf_tick(const FaceLayer &L, int part, uint32_t ms) {
  const uint8_t sky = wf_now.sky;
  switch (part) {
    case WF_COIL: return wf_now.sec / 5;
    case WF_ARROWS: return sky == WFS_RAIN ? ms / 200 : sky == WFS_SNOW ? ms / 250 : sky == WFS_CLOUD ? ms / 400 : 0;
    case WF_STARCLOCK: case WF_STARBAT: return ms / 200;
    case WF_ORBITS: return ms / 66;
    case WF_HANDS: return wf_now.sec;
    case WF_DOTSKY: return GF_SHOW(gf_opt(L)) == 2 ? 0 : gf_sky_tick(ms);
    case WF_TILESKY: return gf_sky_tick(ms);
    case WF_LINESKY: return sky == WFS_RAIN ? (ms / 320) % 3 : sky == WFS_SNOW ? (ms / 640) & 1 : 0;
    case WF_SLASHBAT: return ms / 100;
    case WF_SQBAT: case WF_RIMHOURS: return (ms / 1000) & 1;
    case WF_DTGLYPH: return ((ms / 750) & 3) * 2 + ((ms / 1000) & 1);
    case WF_SECONDS: return ms / 50;
    case WF_ORBSUN: return ms / 250;
    case WF_PLANET: return ms / 420;
    case WF_NIGHTSKY: return sky == WFS_RAIN ? ms / 50 : sky == WFS_SNOW ? ms / 66 : ms / 433;
    default: return 0;
  }
}

// The sky in strips stands by its letters, so the layout says where: the whole line's width, the picture's middle, its half
// and how thick its lines are, the degrees' left side and middle, the word's left side (from the part's middle, at size 1)
enum : uint8_t { GFS_BOTH, GFS_WORD, GFS_PIC, GFS_DEG, GFS_STACK };
struct GfSky { float w, ix, iy, ik, iw, dx, dy, wx; };
static GfSky gf_sky_at;

// The whole list of a part (from its middle, at size 1; what goes along the glass — at its size already)
static void gf_make(const FaceLayer &L, int part, uint32_t ms) {
  const int o = gf_opt(L), show = GF_SHOW(o), al = GF_LINE(o);
  const bool sq = GF_SQ(o), plate = GF_PLATE(o), blink = (ms / 1000) & 1;
  const float k = L.k > 0.05f ? L.k : 1, dk = sq ? 0.86f : 0.8f;
  char s[32];
  switch (part) {
    case WF_DOTTIME:
      gf_clock_text(s, sizeof s, show);
      gf_px(s, 0, 0, 12, dk, al, sq, 64);
      break;
    case WF_TALLTIME:
      gf_clock_text(s, sizeof s, show);
      gf_px_tall(s, 0, 0, 9.2f, sq ? 0.86f : 0.78f, al, sq, 64);
      break;
    case WF_COIL: gf_m_coil(ms); break;
    case WF_ARROWS: gf_m_arrows(L, show, ms); break;
    case WF_STARCLOCK: gf_m_stars(ms); break;
    case WF_ORBITS: gf_m_orbits(ms); break;
    case WF_HANDS: gf_m_hands(ms); break;
    case WF_TILETIME:
      gf_clock_text(s, sizeof s, 0);
      gf_px(s, 3, 0, 9.4f, dk, GF_MID, sq, 64);
      break;
    case WF_DOTLINE:
      gf_date_text(s, sizeof s, show);
      if (plate) gf_plate((gf_cells(s) - 1) * 3.6f, 21.6f, al, 13);
      gf_px(s, 0, 0, 3.6f, dk, al, sq, 64);
      break;
    case WF_RIMWEEK: {
      const int today = (wf_now.t.tm_wday + 6) % 7;  // (from Monday, left to right along the bottom)
      gf_zones(688, 1050, 7, 6, 14 * k, [&](int i) { return 6 - i == today ? GFC_ACC : GFC_DIM; });
      break;
    }
    case WF_DISCDATE:
      gf_dot(0, 0, 93, GFC_ACC);
      gf_date_text(s, sizeof s, GFD_DAY), gf_px(s, 0, -27, 5, dk, GF_MID, sq, 64);
      gf_date_text(s, sizeof s, GFD_NUM), gf_px(s, 0, 23, 6.4f, dk, GF_MID, sq, 64);
      break;
    case WF_MONTH: gf_m_month(); break;
    case WF_DOTSKY: {
      const int cells = gf_cells(wf_now.deg);
      const float d = 4 * (L.p > 0 ? L.p * 0.01f : 1) * (cells > 16 ? 0.85f : 1);  // (a long one — "−12°" — a step smaller)
      const float gap = 9 / k + 4, b = (cells - 0.2f) * d, w = show == 1 ? 52 : show == 2 ? (cells - 1) * d : 52 + gap + b;
      if (plate) gf_plate(w, show == 2 ? 6 * d : 48, al, 13);
      if (show == 2) {
        gf_px(wf_now.deg, 0, 0, d, dk, al, sq, 64);
        break;
      }
      const float x0 = al == GF_LEFT ? 0 : al == GF_RIGHT ? -w : -w / 2;
      gf_pic(x0 + 26, show == 1 ? 0 : -1.2f, 4, sq, ms);
      if (show == 0) gf_px(wf_now.deg, x0 + 52 + gap + 0.4f * d, 0, d, dk, GF_LEFT, sq, 64);
      break;
    }
    case WF_LINESKY:  // (the picture; its letters — items)
      if (plate) gf_plate(gf_sky_at.w, show == GFS_STACK ? 60 : 40, al, 13);
      if (gf_sky_at.ik > 0) gf_strips(gf_sky_at.ix, gf_sky_at.iy, gf_sky_at.ik, gf_sky_at.iw, ms);
      break;
    case WF_TILESKY: gf_pic(-3, -1, 8.6f, sq, ms); break;
    case WF_DISCDEG: {
      const int cells = gf_cells(wf_now.deg);
      gf_dot(0, 0, 93, 64);
      gf_px(wf_now.deg, cells < 10 ? 5 : 3, 0, cells > 16 ? 6.6f : 8.6f, 0.86f, GF_MID, sq, GFC_BLACK);
      break;
    }
    case WF_SLASHBAT: {
      const float c = gf_charge(0.07f);
      gf_cap(-81, 144, 81, -144, 20, GFC_DIM), gf_cap(-81, 144, -81 + 162 * c, 144 - 288 * c, 20, GFC_BAT);
      gf_dot(-95, 169, 10 * (ms ? 1 - 0.28f * (ms % 1000) * 0.001f : 1), GFC_ACC);
      break;
    }
    case WF_DTGLYPH: {  // 378 long (p — another length): the battery's strip, 10, one of 64 breathing in four steps, 10, the red dot
      static const uint8_t BREATH[4] = {64, 38, 16, 38};
      const float w = L.p >= 100 ? L.p : 378, q = L.p >= 100 ? fmaxf(21.6f, 0.17f * w) : 64, bar = w - q - 32, x = -w / 2;
      gf_cap(x, 0, x + bar, 0, 12, GFC_TRACK);
      if (wf_now.pct > 0) gf_cap(x, 0, x + fmaxf(12, bar * wf_now.pct * 0.01f), 0, 12, GFC_BAT);
      gf_cap(x + bar + 10, 0, x + bar + 10 + q, 0, 12, BREATH[(ms / 750) & 3]);
      if (!blink) gf_dot(x + w - 6, 0, 6, GFC_ACC);
      break;
    }
    case WF_SQBAT: {
      const int on = gf_zones_on(54);
      for (int q = 0; q < 7; q++)
        for (int e = 0; e < 9; e++) {
          const float x = (e % 3 - 1) * 13, y = 148 - q * 45 - e / 3 * 13;
          gf_mark(x, y, 5.6f, true, q == 0 ? (blink ? GFC_ACC2 : GFC_ACC) : (q - 1) * 9 + e < on ? GFC_BAT : 7);
        }
      break;
    }
    case WF_RIMBAT: {
      const int on = gf_zones_on(10);
      gf_zones(176, 634, 10, 6, 14 * k, [&](int i) { return 9 - i < on ? GFC_BAT : GFC_DIM; });
      break;
    }
    case WF_STARBAT: {
      static const int8_t UP[10] = {0, -13, 5, -8, 11, 0, -14, 6, -6, 4};
      const int on = gf_zones_on(10);
      for (int i = 0; i < 10; i++) {
        const float x = -155 + i * 34.4f, y = UP[i];
        const bool lit = i < on;
        if (i) {
          const float dy = y - UP[i - 1], e = 9 / halo_sqrt(34.4f * 34.4f + dy * dy);
          gf_line(x - 34.4f * (1 - e), y - dy * (1 - e), x - 34.4f * e, y - dy * e, 2.2f, lit ? 42 : 12);
        }
        gf_dot(x, y, lit ? 5.6f + (ms ? 0.6f * sinf((ms % 6000000) * (1 / 620.0f) + i * 2.4f) : 0) : 4, i == on - 1 ? GFC_ACC : lit ? GFC_BAT : 17);
      }
      break;
    }
    case WF_RIMDOTS: {
      const int on = gf_zones_on(60);
      for (int i = 0; i < 60; i++) {
        const GfRim p = gf_rim(i / 60.0f, 15);
        if (i % 5) gf_dot(p.x + p.nx * 4, p.y + p.ny * 4, 3 * k, i < on ? GFC_BAT : 14);
        else gf_cap(p.x - p.nx * 2, p.y - p.ny * 2, p.x + p.nx * 20 * k, p.y + p.ny * 20 * k, 6.5f * k, i < on ? GFC_BAT : 13);
      }
      break;
    }
    case WF_TILEBAT: {
      const int on = gf_zones_on(6);
      for (int i = 0; i < 6; i++) gf_rect(-19, 50 - i * 25, 19, 67 - i * 25, 8.5f, i < on ? GFC_BAT : 15);
      break;
    }
    case WF_RIMHOURS: {
      const int h = wf_now.t.tm_hour;
      gf_zones(1098, 1592, 24, 4, 14 * k, [&](int i) { return i < h ? 64 : i == h ? (blink ? 35 : 64) : 11; });
      break;
    }
    case WF_HILL: gf_m_hill(); break;
    case WF_DAYRIM: gf_m_dayrim(k); break;
    case WF_SECONDS: {
      const GfRim p = gf_rim(ms ? wf_seconds(ms) / 60 : 0, 15);
      gf_dot(p.x + p.nx * 36, p.y + p.ny * 36, 6.5f * k, GFC_ACC);
      break;
    }
    case WF_RIBBON: gf_m_ribbon(); break;
    case WF_ORBSUN: gf_m_orbsun(ms); break;
    case WF_PLANET: gf_m_planet(show, ms); break;
    case WF_NIGHTSKY: gf_m_night(ms); break;
    default: break;
  }
}
// Along the glass a part keeps to it: its size is how thick it is, not how far its dots stand from the middle
static inline bool gf_by_glass(int part) {
  return part == WF_RIMWEEK || part == WF_RIMBAT || part == WF_RIMDOTS || part == WF_RIMHOURS || part == WF_DAYRIM || part == WF_SECONDS;
}

// ---------- The layer: its list, its Halo items, its place ----------
static size_t gf_room_of(int part) {  // the list's room after the part's items (none — no list)
  const int cap = gf_has(part) ? gf_spec(part).cap : 0;
  return cap ? sizeof(GfList) + (cap / GF_CHUNK + 1) * sizeof(GfBox) + cap * sizeof(GfShape) : 0;
}
static void gf_build(const FaceLayer &L, WfRun &P, void *room) {
  const int cap = gf_spec(P.part).cap;
  if (cap) {
    P.g = (GfList *)room;
    P.g->box = (GfBox *)(P.g + 1), P.g->s = (GfShape *)(P.g->box + cap / GF_CHUNK + 1), P.g->cap = cap;
    P.g->loose = P.part == WF_PLANET || P.part == WF_NIGHTSKY;
    if (cap > gf_tmp_cap) {
      free(gf_tmp);
#ifdef __EMSCRIPTEN__
      gf_tmp = (GfShape *)malloc(cap * sizeof(GfShape));
#else
      gf_tmp = (GfShape *)heap_caps_malloc(cap * sizeof(GfShape), MALLOC_CAP_SPIRAM);
#endif
      gf_tmp_cap = gf_tmp ? cap : 0;
    }
  }
  if (L.font) P.mid = halo_text_mid(*L.font, P.part == WF_TEXTDATE ? "ABEFHKMNT0258" : "0258");
  if (L.font2) P.mid2 = halo_text_mid(*L.font2, "ACPRS");
}

static inline uint32_t gf_mix(uint32_t h, uint32_t v) {
  h = (h ^ v) * 0x9E3779B1u;
  return h ^ h >> 15;
}
// What a list is made of: the same number — the same list (the view and the colours are not in it)
static uint32_t gf_shown_sig(const FaceLayer &L, int part, uint32_t tick) {
  const WfNow &N = wf_now;
  uint32_t deg[2];
  memcpy(deg, N.deg, sizeof deg);
  uint32_t h = gf_mix(gf_mix(part, tick), gf_opt(L));
  h = gf_mix(gf_mix(h, fc_fbits(L.p)), fc_fbits(L.k));
  h = gf_mix(h, N.t.tm_min | fc_shown_hour(N.t.tm_hour) << 8 | N.t.tm_hour << 16 | N.t.tm_mday << 24);
  h = gf_mix(h, N.t.tm_mon | N.t.tm_wday << 8 | (N.pct & 255) << 16 | N.sky << 24);
  h = gf_mix(h, N.t.tm_year | fc_calm << 16 | lang_ru(FL_WFACE) << 17 | N.day << 18);
  h = gf_mix(gf_mix(h, fc_fbits(N.rise)), fc_fbits(N.set));
  h = gf_mix(gf_mix(h, deg[0]), deg[1]);
  if (part == WF_ARROWS) h = gf_mix(gf_mix(h, fc_fbits(L.dx)), fc_fbits(L.dy));  // (only where the glass is)
  return h;
}
static const uint32_t GF_RED = 0xE3170A;
static inline uint32_t gf_bat_col(const FaceLayer &L, int part) {  // charging — green, low — red (the strips of before — as they were)
  if (part == WF_DTGLYPH && L.p < 100) return wf_bat_col(L.color);
  return wf_now.chg ? WF_GREEN : wf_now.pct >= 0 && wf_now.pct < 20 ? GF_RED : L.color;
}
// A colour of the list for the panel: turned by the dock, dimmed by a on black. A grey stays grey: the panel has 32 levels
// of red and blue and 64 of green — rounded apart, a dark grey comes out greenish or pink
static uint16_t gf_col(uint32_t rgb, float k) {
  rgb = wf_tint(rgb);
  const float r = (rgb >> 16 & 255) * k, g = (rgb >> 8 & 255) * k, b = (rgb & 255) * k;
  const int r5 = (int)(r * (31 / 255.0f) + 0.5f), b5 = (int)(b * (31 / 255.0f) + 0.5f);
  int g6 = (int)(g * (63 / 255.0f) + 0.5f);
  if ((rgb >> 16 & 255) == (rgb >> 8 & 255) && (rgb >> 8 & 255) == (rgb & 255)) g6 = 2 * r5 + (r5 >> 4);
  const uint16_t c = (uint16_t)(r5 << 11 | g6 << 5 | b5);
  return HALO_PX(c);
}
static inline uint32_t gf_ink(uint32_t rgb) { return gf_rgb(gf_col(rgb, 1)); }  // the same for Halo's items
static void gf_palette(GfList &G, const FaceLayer &L, int part, float k) {
  for (int i = 0; i <= 64; i++) G.pal[i] = gf_col(L.color, k * i * (1 / 64.0f));
  G.pal[GFC_DIM] = gf_col(L.color2, k), G.pal[GFC_ACC] = gf_col(L.color3, k), G.pal[GFC_ACC2] = gf_col(L.color3, k * 0.52f);
  G.pal[GFC_BAT] = gf_col(gf_bat_col(L, part), k), G.pal[GFC_TRACK] = gf_col(0x262626, k), G.pal[GFC_BLACK] = 0;
}
static GfBox gf_bounds(const GfShape &s, float ring) {
  int x0, y0, x1, y1;
  switch (s.kind) {
    case GF_DOT: x0 = s.x - s.w, x1 = s.x + s.w, y0 = s.y - s.w, y1 = s.y + s.w; break;
    case GF_BOX: x0 = s.x - s.u, x1 = s.x + s.u, y0 = s.y - s.v, y1 = s.y + s.v; break;
    case GF_SEG: {
      const float a = s.u * (1 / 4096.0f), b = s.v * (1 / 4096.0f), ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
      const float ri = ring * 16 - s.w, ro = ring * 16 + s.w;
      x0 = x1 = s.x + (int)(ca * ri), y0 = y1 = s.y + (int)(sa * ri);
      for (const float *q : {&ca, &cb})
        for (float r : {ri, ro}) {
          const int px = s.x + (int)(*q * r), py = s.y + (int)((q == &ca ? sa : sb) * r);
          x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
        }
      x0--, y0--, x1++, y1++;
      break;
    }
    default:
      x0 = (s.x < s.u ? s.x : s.u) - s.w, x1 = (s.x > s.u ? s.x : s.u) + s.w;
      y0 = (s.y < s.v ? s.y : s.v) - s.w, y1 = (s.y > s.v ? s.y : s.v) + s.w;
  }
  return {(int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1};
}
static inline void gf_grow(GfBox &a, const GfBox &b) {
  if (b.x0 < a.x0) a.x0 = b.x0;
  if (b.y0 < a.y0) a.y0 = b.y0;
  if (b.x1 > a.x1) a.x1 = b.x1;
  if (b.y1 > a.y1) a.y1 = b.y1;
}
static const GfBox GF_NONE = {32767, 32767, -32768, -32768};
static void gf_damage(const GfBox &b, float ox, float oy, float sc) {
  if (b.x1 < b.x0) return;
  const float k = sc * 0.0625f;
  halo_damage_f(ox + b.x0 * k - 1, oy + b.y0 * k - 1, ox + b.x1 * k + 1, oy + b.y1 * k + 1);
}
// The list for this frame: made again if what it shows changed, moved if the view did; what differs is drawn again
static void gf_commit(GfList &G, const FaceLayer &L, int part, uint32_t ms, uint32_t sig, float ox, float oy, float sc, int A,
                      uint32_t inks, float dim) {
  const bool fresh = !G.made || G.sig != sig;
  const bool moved = !G.shown || ox != G.ox || oy != G.oy || sc != G.sc || A != G.A || inks != G.inks;
  if (!fresh && !moved) return;
  if (moved && G.shown) halo_damage_f(G.b[0], G.b[1], G.b[2], G.b[3]);  // (where it was)
  if (fresh) {
    gf_n = 0, gf_room = G.cap < gf_tmp_cap ? G.cap : gf_tmp_cap, gf_ring = 0;
    gf_make(L, part, ms);
#ifdef __EMSCRIPTEN__
    if (gf_lost) LOG("wface: part %d has %d shapes more than its %d (GF_SPEC)\n", part, gf_lost, gf_room), gf_lost = 0;
#endif
    const int n = gf_n > G.n ? gf_n : G.n;
    for (int from = 0, c = 0; from < n; from += GF_CHUNK, c++) {
      GfBox all = GF_NONE, changed = GF_NONE;
      for (int q = from; q < n && q < from + GF_CHUNK; q++) {
        const bool is = q < gf_n, was = q < G.n;
        if (is) gf_grow(all, gf_bounds(gf_tmp[q], gf_ring));
        if (moved || (is && was && !memcmp(&gf_tmp[q], &G.s[q], sizeof(GfShape)))) continue;
        GfBox b = is ? gf_bounds(gf_tmp[q], gf_ring) : GF_NONE, o = was ? gf_bounds(G.s[q], G.ring) : GF_NONE;
        if (G.loose) gf_damage(b, ox, oy, sc), gf_damage(o, ox, oy, sc);
        else gf_grow(changed, b), gf_grow(changed, o);
      }
      gf_damage(changed, ox, oy, sc);
      if (from < gf_n) G.box[c] = all;
    }
    memcpy(G.s, gf_tmp, gf_n * sizeof(GfShape));
    G.n = gf_n, G.ring = gf_ring, G.sig = sig, G.made = true;
  }
  if (inks != G.inks || !G.shown) gf_palette(G, L, part, dim);
  G.ox = ox, G.oy = oy, G.sc = sc, G.A = A, G.inks = inks, G.shown = G.n > 0;
  GfBox all = GF_NONE;
  for (int from = 0, c = 0; from < G.n; from += GF_CHUNK, c++) gf_grow(all, G.box[c]);
  const float k = sc * 0.0625f;
  G.b[0] = ox + all.x0 * k - 1, G.b[1] = oy + all.y0 * k - 1, G.b[2] = ox + all.x1 * k + 1, G.b[3] = oy + all.y1 * k + 1;
  if (moved && G.shown) halo_damage_f(G.b[0], G.b[1], G.b[2], G.b[3]);
}

// A line in the layer's own font, baked at its size (studio.py wface_font; one on its way — the one there is, drawn at the
// size asked): px — its size, x — its middle, left or right side by al, y — the middle of its letters. By the pen, not by
// the ink: a number that changes never moves
static void gf_text(HaloItem &it, const HaloFont *f, float mid, const char *s, int al, float x, float y, float px, uint32_t col,
                    float a, const HaloView &v) {
  it.kind = HI_TEXT, it.font = f, it.text = s, it.align = al == GF_LEFT ? 0 : al == GF_RIGHT ? 2 : 1, it.color = gf_ink(col);
  it.scale = f ? px / f->size : 1, it.x = x, it.y = f ? y + (f->line / 2.0f - mid) * it.scale : y, it.alpha = f ? a : 0;
  it.on_black = true, it.on = nullptr, it.spacing = 0;
  halo_view_commit(it, v);
}
static inline float gf_width(const HaloFont *f, const char *s, float px) { return f ? halo_text_width(*f, s) * px / f->size : 0; }
// (from a0 to a1 with its round ends)
static void gf_arc(HaloItem &it, float x, float y, float r, float w, float a0, float a1, uint32_t col, float a, const HaloView &v) {
  const float end = w / 2 / r;
  it.kind = HI_ARC, it.x = x, it.y = y, it.r = r, it.w = w, it.a0 = a0 + end, it.a1 = fmaxf(a0 + end + 0.001f, a1 - end), it.scale = 1, it.color = gf_ink(col);
  it.alpha = a1 > a0 ? a : 0, it.on_black = true, it.on = nullptr;
  halo_view_commit(it, v);
}
// A tile w × h: a corner by the glass's own goes along it, the others — 34; no two of one side longer than the side
static void gf_tile(HaloItem &it, float x, float y, float w, float h, uint32_t col, float a, const HaloView &v) {
  const float l = x - w / 2, t = y - h / 2, r = HALO_W - (x + w / 2), b = HALO_H - (y + h / 2), most = 0.93f * fminf(w, h);
  auto corner = [&](float ex, float ey) {
    const float in = ex > ey ? ex : ey;
    return fminf(most, in < 40 && ex > -20 && ey > -20 ? GF_GLASS - in : 34);
  };
  const float tl = corner(l, t), tr = corner(r, t), br = corner(r, b), bl = corner(l, b);
  const float k = fminf(1, fminf(fminf(w / (tl + tr), w / (bl + br)), fminf(h / (tl + bl), h / (tr + br))));
  it.kind = HI_RRECT4, it.x = x, it.y = y, it.w = w, it.h = h, it.r = tl * k, it.a0 = tr * k, it.a1 = br * k, it.v = bl * k;
  it.scale = 1, it.color = gf_ink(col), it.alpha = a, it.on_black = true, it.on = nullptr;
  halo_view_commit(it, v);
}
// The degrees in letters: with a true minus (the dots have their own)
static void gf_deg_text(char *o, size_t n) {
  const char *d = wf_now.deg;
  const bool cold = d[0] == '-' && d[1] >= '0' && d[1] <= '9';
  snprintf(o, n, "%s%.7s", cold ? "\u2212" : "", d + cold);
}
// The sky in strips and its degrees: how wide the line is and where its pieces stand
static GfSky gf_sky_line(const FaceLayer &L, const char *deg, const char *word) {
  const int o = gf_opt(L), show = GF_SHOW(o), al = GF_LINE(o);
  const float wd = gf_width(L.font, deg, 27), k = 19.4f;
  if (show == GFS_STACK) return {fmaxf(wd, 44), -2.2f, -18.4f, 21.6f, 4.3f, -wd / 2, 20.5f, 0};
  GfSky q = {0, 0, -1, k, 4, 0, 0, 0};
  const float icon = show == GFS_DEG ? 0 : 2 * k, text = show == GFS_PIC ? 0 : wd, more = show == GFS_WORD ? gf_width(L.font2, word, 25) : 0;
  q.w = icon + (icon > 0 && text > 0 ? 12 : 0) + text + (more > 0 ? 12 + more : 0);
  const float x = al == GF_LEFT ? 0 : al == GF_RIGHT ? -q.w : -q.w / 2;
  if (icon <= 0) q.ik = 0;
  q.ix = x + k, q.dx = x + icon + (icon > 0 ? 12 : 0), q.wx = q.dx + text + 12;
  return q;
}

// Under the hands (WF_HANDS on the same screen) a date or a weather gives way to the minute hand: it stands above or below
// their middle, away from the hour hand, till the hand is past — out at one place, in at the other, 0.6 s
static float gf_aside(const FaceScreen &S, const FaceLayer &L, WfRun &P, uint32_t ms, float &x, float &y) {
  const FaceLayer *H = nullptr;
  for (int j = 0; j < S.n; j++) {
    const FaceLayer &q = S.layers[j];
    if (q.kind == FL_WFACE && !q.hidden && (int)(q.p2 + 0.5f) == WF_HANDS) H = &q;
  }
  if (!H || GF_LINE(gf_opt(L)) != GF_MID) {
    P.aside = false, P.gone = 0;
    return 1;
  }
  const float k = H->k > 0.05f ? H->k : 1, hx = CX + H->dx, hy = CY + H->dy, dx = x - hx, dy = y - hy, d = halo_sqrt(dx * dx + dy * dy);
  const bool now = d > 40 * k && d < 190 * k && fabsf(gf_wrap(atan2f(dx, -dy) - gf_minute_hand(0))) < 0.48f;
  if (now != P.aside) P.aside = now, P.gone = P.sig_ok && ms ? ms : 0;
  float a = 1;
  bool there = P.aside;
  if (P.gone) {
    const uint32_t t = ms - P.gone;
    if (!ms || t >= 600) P.gone = 0;
    else if (t < 300) there = !there, a = 1 - t / 300.0f;
    else a = (t - 300) / 300.0f;
  }
  if (there) x = hx, y = hy + (cosf(gf_hour_hand()) > 0 ? 103 : -103) * k;
  return a;
}

// The Halo items of a part: letters of a baked font, tiles, long arcs. x, y — its middle, a — how opaque (the view's own
// comes with halo_view_commit)
static void gf_put_items(const FaceLayer &L, WfRun &P, float x, float y, float s, float a, const HaloView &v, const GfSky &sky) {
  const WfNow &N = wf_now;
  const int o = gf_opt(L), show = GF_SHOW(o), al = GF_LINE(o);
  const uint32_t ink = L.color, dim = L.color2;
  HaloItem *it = P.it;
  switch (P.part) {
    case WF_THINTIME:
      gf_clock_text(P.b, sizeof P.b, show);
      gf_text(it[0], L.font, P.mid, P.b, al, x, y, 148 * s, ink, a, v);
      break;
    case WF_TILETIME: gf_tile(it[0], x, y, 286 * s, 186 * s, dim, a, v); break;
    case WF_TILESKY: gf_tile(it[0], x, y, 178 * s, 186 * s, dim, a, v); break;
    case WF_TILEBAT: gf_tile(it[0], x, y, 82 * s, 186 * s, dim, a, v); break;
    case WF_TEXTDATE: {  // 0 — "Friday 28 August", 1 … 6 — as the dots' (gf_date_text), 7 — FRI over 28
      const struct tm &t = N.t;
      const bool stack = show == 7;
      if (show == 0) {
        if (lang_ru(FL_WFACE)) {
          char mon[24];
          snprintf(mon, sizeof mon, "%s", RU_MON_DATE[t.tm_mon % 12]), lang_lower(mon);
          snprintf(P.b, sizeof P.b, "%s %d %s", wf_dow(t.tm_wday % 7), t.tm_mday, mon);  // («Пятница 28 августа»)
        } else snprintf(P.b, sizeof P.b, "%s %d %s", WF_DOW[t.tm_wday % 7], t.tm_mday, WF_MON[t.tm_mon % 12]);
      } else gf_date_text(P.b, sizeof P.b, stack ? GFD_DAY : show - 1);
      gf_date_text(P.c, sizeof P.c, GFD_NUM);
      const float w = fmaxf(gf_width(L.font, P.b, 25), stack ? gf_width(L.font, P.c, 25) : 0) + 26, h = stack ? 66 : 40;
      const float px = al == GF_LEFT ? w / 2 - 13 : al == GF_RIGHT ? 13 - w / 2 : 0;
      it[0].kind = HI_RRECT, it[0].x = x + px * s, it[0].y = y, it[0].w = w * s, it[0].h = h * s, it[0].r = 20 * s, it[0].scale = 1;
      it[0].color = 0, it[0].alpha = GF_PLATE(o) ? a : 0, it[0].on_black = true, it[0].on = nullptr;
      halo_view_commit(it[0], v);
      gf_text(it[1], L.font, P.mid, P.b, al, x, stack ? y - 15 * s : y, 25 * s, ink, a, v);
      gf_text(it[2], L.font, P.mid, P.c, al, x, y + 15 * s, 25 * s, dim, stack ? a : 0, v);
      break;
    }
    case WF_MONTH: {  // today's number on its red dot
      float cx, cy;
      gf_month_at(N.t.tm_mday, cx, cy);
      snprintf(P.a, sizeof P.a, "%d", N.t.tm_mday);
      gf_text(it[0], L.font, P.mid, P.a, GF_MID, x + cx * s, y + cy * s, 19 * s, ink, a, v);
      break;
    }
    case WF_LINESKY:
      gf_text(it[0], L.font, P.mid, P.a, GF_LEFT, x + sky.dx * s, y + sky.dy * s, 27 * s, ink, show == GFS_PIC ? 0 : a, v);
      gf_text(it[1], L.font2, P.mid2, wf_sky_word(N.sky), GF_LEFT, x + sky.wx * s, y, 25 * s, dim, show == GFS_WORD ? a : 0, v);
      break;
    case WF_RINGBAT:
      gf_arc(it[0], x, y, 170 * s, 9 * s, 0.05f, GF_TAU - 0.05f, dim, a, v);
      gf_arc(it[1], x, y, 170 * s, 9 * s, 0.05f, 0.05f + (GF_TAU - 0.1f) * gf_charge(0.03f), gf_bat_col(L, P.part), a, v);
      break;
    case WF_PLANETBAT:  // (the planet's limb: WF_PLANET's middle and radius)
      gf_arc(it[0], x, y + 355 * s, 384 * s, 7 * s, -0.62f, 0.62f, dim, a, v);
      gf_arc(it[1], x, y + 355 * s, 384 * s, 7 * s, -0.58f, -0.58f + 1.16f * gf_charge(0.03f), gf_bat_col(L, P.part), a, v);
      break;
    case WF_ORBBAT: {  // (the outermost orbit of WF_ORBITS, lit from the bottom)
      const float mid = HALO_PI / 2;
      gf_arc(it[0], x - 285 * s, y, 466 * s, 13 * s, mid - 0.235f, mid + 0.235f, dim, a, v);
      gf_arc(it[1], x - 285 * s, y, 466 * s, 13 * s, mid + 0.235f - 0.47f * gf_charge(0.05f), mid + 0.235f, gf_bat_col(L, P.part), a, v);
      break;
    }
    case WF_RIBBON: {  // the hours under their marks (none — by the needle)
      const int first = (int)ceilf(N.hr - 2.3f);
      for (int j = 0; j < 5; j++) {
        const float hx = gf_tape((first + j) * 12), far = fabsf(hx);
        const bool on = first + j <= N.hr + 2.3f;
        char *t = P.b + j * 4;
        snprintf(t, 4, "%02d", fc_shown_hour(((first + j) % 24 + 24) % 24));
        gf_text(it[j], L.font, P.mid, t, GF_MID, x + hx * s, y + 46 * s, 24 * s, ink,
                on ? a * 0.8f * (1 - gf_smooth(120, 246, far)) * gf_smooth(10, 34, far) : 0, v);
      }
      break;
    }
    default: break;
  }
}

static void gf_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  WfRun &P = *R.wf;
  const int part = P.part;
  wf_read();
  const uint32_t ms = fc_calm ? 0 : (halo_ms() | 1), tick = ms ? gf_tick(L, part, ms) : 0;
  const float s = L.k > 0.05f ? L.k : 1;
  float x = CX + L.dx, y = CY + L.dy;
  R.ax = x, R.ay = y;
  if (part == WF_DOTLINE || part == WF_TEXTDATE || part == WF_DOTSKY || part == WF_LINESKY) a *= gf_aside(S, L, P, ms, x, y);
  const float all = a * v.a;
  const bool over = v.over && v.a < 0.999f;  // (over another screen: blended; on black — dimmer colours, the same and cheaper)
  const uint32_t shown = gf_shown_sig(L, part, tick);
  uint32_t inks = gf_mix(gf_mix(gf_mix(gf_mix(7, L.color), L.color2), L.color3), gf_bat_col(L, part));
  inks = gf_mix(gf_mix(gf_mix(inks, fc_fbits(dock_k)), dock_col), over ? 0 : fc_fbits(all));
  uint32_t sig = gf_mix(gf_mix(gf_mix(gf_mix(shown, inks), fc_fbits(x)), fc_fbits(y)), fc_fbits(all));
  sig = gf_mix(gf_mix(gf_mix(gf_mix(sig, fc_fbits(v.x)), fc_fbits(v.y)), fc_fbits(v.s)), over);
  if (P.sig_ok && P.sig == sig) return;  // (nothing changed: all of it stands)
  P.sig = sig, P.sig_ok = true;
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  P.vis = all > 0.004f;
  if (!P.vis) {
    for (int j = 0; j < P.n; j++)
      if (P.it[j].shown || P.it[j].alpha > 0) P.it[j].alpha = 0, halo_view_commit(P.it[j], v);
    if (P.g && P.g->shown) halo_damage_f(P.g->b[0], P.g->b[1], P.g->b[2], P.g->b[3]), P.g->shown = false;
    return;
  }
  if (part == WF_LINESKY) gf_deg_text(P.a, sizeof P.a);
  const GfSky sky = part == WF_LINESKY ? gf_sky_line(L, P.a, wf_sky_word(wf_now.sky)) : GfSky{};
  if (P.n) gf_put_items(L, P, x, y, s, a, v, sky);
  if (P.g) {
    gf_sky_at = sky;
    gf_commit(*P.g, L, part, ms, shown, halo_view_x(v, x), halo_view_y(v, y), (gf_by_glass(part) ? 1 : s) * v.s,
              over ? (int)(all * 256 + 0.5f) : 256, inks, over ? 1 : all);
    if (P.g->shown) memcpy(R.box, P.g->b, sizeof P.g->b);
  }
  for (int j = 0; j < P.n; j++) box_add(R.box, P.it[j]);
}

static void gf_draw_part(const WfRun &P) {
  const int below = gf_spec(P.part).below;
  for (int j = 0; j < below; j++) halo_item_draw(P.it[j]);
  if (P.g) gf_draw(*P.g);
  for (int j = below; j < P.n; j++) halo_item_draw(P.it[j]);
}
