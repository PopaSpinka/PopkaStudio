// Soft3D — a small software 3D renderer for boards without a graphics chip; no libraries inside, so the same scene is checked
// on a Mac (experiments/*/mac/preview.cpp) before a flash. Used by experiments/Tavern3D and experiments/Race3D.
//
// How a frame is made (240 x 240, the board shows it doubled — lcd4b_240.h):
//   1. look(cam); the scene puts its quads into camera space (view) and gives them to polygon(), from both cores at once:
//      clipped at the near plane, kept as convex polygons with their edges and planes;
//   2. frame_sort(): near to far, so what is hidden fails the depth test before it is textured;
//   3. band(): horizontal bands, both cores: depth-tested spans. Near polygons divide by the depth once in 16 pixels; those
//      with little depth in them go in whole numbers, without divisions.
// A pixel = cmap[light][texel]: textures are 64 x 64 8-bit indices (mips 32 x 32), the scene fills the colormap — lamp light
// in the tavern, fog in the race. Include once, into the sketch: everything is static.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <initializer_list>

#ifndef TV_FAST
#define TV_FAST  // the board: IRAM_ATTR
#endif
#ifndef TV_ALLOC  // big things
#define TV_ALLOC(n) calloc(1, n)
#define TV_ALLOC_FAST(n) calloc(1, n)
#endif

#ifndef TW  // (another screen: its half says its own four before this file — amoled206.h)
#define TW 240
#define TH 240
#define BAND 24  // rows in a band
#define FOCAL 150.0f
#endif
#ifndef ZNEAR
#define ZNEAR 0.1f
#endif
#ifndef ZSCALE
#define ZSCALE 6500.0f  // 1/z into 16 bits
#endif
#ifndef ZBACK  // (a sketch with several scenes: ZNEAR, ZSCALE and this one are its variables)
#define ZBACK (1 / (ZSCALE * 32768.0f))
#endif
#ifndef MAX_T
#define MAX_T 2000
#endif

static inline float rcp(float a) {
#ifdef __XTENSA__
  float r, t;
  asm("recip0.s %0, %2\n const.s %1, 1\n msub.s %1, %2, %0\n madd.s %0, %0, %1\n const.s %1, 1\n msub.s %1, %2, %0\n"
      "maddn.s %0, %0, %1\n" : "=&f"(r), "=&f"(t) : "f"(a));
  return r;
#else
  return 1.0f / a;
#endif
}
static inline float fmin2(float a, float b) { return a < b ? a : b; }
static inline float fmax2(float a, float b) { return a > b ? a : b; }

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline V3 norm(V3 a) { return a * (1.0f / sqrtf(dot(a, a) + 1e-12f)); }

static uint32_t tv_seed = 12345;
static inline uint32_t rnd() { return tv_seed = tv_seed * 1664525u + 1013904223u, tv_seed ^ tv_seed >> 15; }
static inline float rndf() { return (rnd() & 0xFFFF) / 65536.0f; }

static uint16_t *cmap;  // [64][256]: light x colour
#define PX(ramp, shade) ((uint8_t)((ramp) << 4 | (shade)))  // 16 ramps x 16 shades
static inline uint16_t to565(float r, float g, float b) {
  const int R = (int)fmin2(fmax2(r, 0), 255), G = (int)fmin2(fmax2(g, 0), 255), B = (int)fmin2(fmax2(b, 0), 255);
  return (uint16_t)((R >> 3) << 11 | (G >> 2) << 5 | B >> 3);
}

enum { K_SOLID, K_KEYED, K_GLOW, K_DARK, K_SMALL };  // keyed: texel 0 is a hole; glow: added to what is there; dark: half of it

static const uint8_t font5[][5] = {  // columns, the low bit on top: 0-9, A-Z, then . : /
    {62, 81, 73, 69, 62}, {0, 66, 127, 64, 0}, {66, 97, 81, 73, 70}, {33, 65, 69, 75, 49}, {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57}, {60, 74, 73, 73, 48},
    {1, 113, 9, 5, 3}, {54, 73, 73, 73, 54}, {6, 73, 73, 41, 30},
    {126, 17, 17, 17, 126}, {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34}, {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1}, {62, 65, 73, 73, 122},
    {127, 8, 8, 8, 127}, {0, 65, 127, 65, 0}, {32, 64, 65, 63, 1}, {127, 8, 20, 34, 65}, {127, 64, 64, 64, 64}, {127, 2, 12, 2, 127}, {127, 4, 8, 16, 127},
    {62, 65, 65, 65, 62}, {127, 9, 9, 9, 6}, {62, 65, 81, 33, 94}, {127, 9, 25, 41, 70}, {70, 73, 73, 73, 49}, {1, 1, 127, 1, 1}, {63, 64, 64, 64, 63},
    {31, 32, 64, 32, 31}, {63, 64, 56, 64, 63}, {99, 20, 8, 20, 99}, {7, 8, 112, 8, 7}, {97, 81, 73, 69, 67},
    {0, 96, 96, 0, 0}, {0, 54, 54, 0, 0}, {32, 16, 8, 4, 2}};
static int glyph_of(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return c == '.' ? 36 : c == ':' ? 37 : c == '/' ? 38 : -1;
}

static inline int sh(float s) { return s < 1 ? 1 : s > 15 ? 15 : (int)s; }
static float noise(int x, int y, int cell, int seed) {  // smooth, wraps at 64
  const int n = 64 / cell, xi = x / cell, yi = y / cell;
  const float fx = (x % cell) / (float)cell, fy = (y % cell) / (float)cell;
  auto h = [&](int a, int b) { uint32_t v = (uint32_t)((a % n) * 7919 + (b % n) * 104729 + seed * 1299709); v ^= v >> 13; v *= 0x5bd1e995; v ^= v >> 15; return (v & 1023) / 1023.0f; };
  const float a = h(xi, yi) * (1 - fx) + h(xi + 1, yi) * fx, b = h(xi, yi + 1) * (1 - fx) + h(xi + 1, yi + 1) * fx;
  return a * (1 - fy) + b * fy;
}

static void make_mip(const uint8_t *t, uint8_t *mip) {  // 2 x 2 texels averaged within a ramp
  for (int y = 0; y < 64; y += 2)
    for (int x = 0; x < 64; x += 2) {
      const uint8_t *p = t + y * 64 + x, q[4] = {p[0], p[1], p[64], p[65]};
      const int ramp = q[(x >> 1) & 3] >> 4;
      int s = 0, n = 0;
      for (uint8_t c : q) if (c >> 4 == ramp) s += c & 15, n++;
      mip[y / 2 * 32 + x / 2] = PX(ramp, (s + n / 2) / n);
    }
}

// ---------- A frame ----------
struct Cam { V3 p; float yaw, pitch; };
struct Edge { int32_t x, dx; uint8_t top, bot, right, pad; };  // 16.16, x is for the row `top`
union Num { int32_t i; float f; };
struct Poly {  // a convex polygon on the screen; a value = base + column * _x + row * _y
  Edge e[5];
  int32_t z, zx, zy;         // 1/z: 17.15, whole numbers that may wrap
  Num u, ux, uy, l, lx, ly;  // flat: u is both texture coordinates in one word (u 6.10, v 6.10), l is 16.16.
  float v, vx, vy;           // deep: u/z, v/z, l/z
  const uint8_t *t;
  uint8_t kind, n, deep, small;
};
struct TV { float x, y, z, l; };  // camera space
struct PV { float x, y, iz, u, v, l; };  // on the screen
static Poly *tri;
static uint8_t *t_top, *t_bot, *t_key;
static uint16_t *t_order;
static volatile int n_tri, quad_next;

static void soft3d_init() {
  tri = (Poly *)TV_ALLOC(MAX_T * sizeof(Poly));
  t_top = (uint8_t *)TV_ALLOC_FAST(MAX_T), t_bot = (uint8_t *)TV_ALLOC_FAST(MAX_T), t_key = (uint8_t *)TV_ALLOC_FAST(MAX_T);
  t_order = (uint16_t *)TV_ALLOC_FAST(MAX_T * 2);
}

static inline int32_t toi(float f) {
  return f > 2.1e9f ? 2100000000 : f < -2.1e9f ? -2100000000 : (int32_t)f;
}

static void TV_FAST emit(const PV *p, int n, const uint8_t *t, int kind, int key, bool small) {
  float lo = 1e9f, hi = -1e9f, left = 1e9f, right = -1e9f, zlo = 1e9f, zhi = 0;
  for (int i = 0; i < n; i++) {
    lo = fmin2(lo, p[i].y), hi = fmax2(hi, p[i].y), left = fmin2(left, p[i].x), right = fmax2(right, p[i].x);
    zlo = fmin2(zlo, p[i].iz), zhi = fmax2(zhi, p[i].iz);
  }
  if (hi <= 0.5f || lo >= TH - 0.5f || right <= 0.5f || left >= TW - 0.5f) return;
  const int top = lo <= 0.5f ? 0 : (int)(lo + 0.5f), bot = hi >= TH - 0.5f ? TH : (int)(hi + 0.5f);  // rows whose middle is inside
  if (top >= bot) return;
  // The planes come from the corner that spans the most
  const PV *a = &p[0], *b = &p[1], *c = &p[2];
  float det = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
  if (n > 3) {
    const PV *d = &p[3];
    const float det2 = (c->x - a->x) * (d->y - a->y) - (d->x - a->x) * (c->y - a->y);
    if (fabsf(det2) > fabsf(det)) b = c, c = d, det = det2;
  }
  if (fabsf(det) < 0.004f) return;
  const int at = __atomic_fetch_add(&n_tri, 1, __ATOMIC_RELAXED);  // both cores add polygons
  if (at >= MAX_T) return;
  Poly &r = tri[at];
  int m = 0;
  for (int i = 0; i < n; i++) {
    const PV *q = &p[i], *w = &p[i + 1 < n ? i + 1 : 0];
    const bool down = w->y > q->y;
    if (!down) { const PV *x = q; q = w, w = x; }
    if (w->y <= 0.5f || q->y >= TH - 0.5f) continue;
    Edge &e = r.e[m];
    e.top = q->y <= 0.5f ? 0 : (int)(q->y + 0.5f), e.bot = w->y >= TH - 0.5f ? TH : (int)(w->y + 0.5f);
    if (e.top >= e.bot) continue;
    const float k = (w->x - q->x) * rcp(w->y - q->y), x = q->x + (e.top + 0.5f - q->y) * k + 0.5f;
    e.x = toi(fmin2(fmax2(x, -16000), 16000) * 65536), e.dx = toi(fmin2(fmax2(k, -16000), 16000) * 65536);
    e.right = down == (det > 0);
    m++;
  }
  r.n = m;
  const float id = rcp(det), dx1 = b->x - a->x, dy1 = b->y - a->y, dx2 = c->x - a->x, dy2 = c->y - a->y;
  // Whole numbers start from a pixel by the polygon: far outside it a value could leave 32 bits
  const int ax = a->x < 0 ? 0 : a->x > TW - 1 ? TW - 1 : (int)a->x, ay = a->y < 0 ? 0 : a->y > TH - 1 ? TH - 1 : (int)a->y;
  const float ox = ax + 0.5f - a->x, oy = ay + 0.5f - a->y, fx = 0.5f - a->x, fy = 0.5f - a->y;
  float gx, gy;
#define GRAD(A, B, C)                                                                                     \
  {                                                                                                       \
    const float d1 = (B) - (A), d2 = (C) - (A);                                                           \
    gx = (d1 * dy2 - d2 * dy1) * id, gy = (d2 * dx1 - d1 * dx2) * id;                                     \
  }
#define WHOLE(A, S, F, FX, FY)                                                                            \
  FX = toi(gx * (S)), FY = toi(gy * (S)),                                                                 \
  F = (int32_t)((uint32_t)toi(((A) + gx * ox + gy * oy) * (S)) - (uint32_t)FX * ax - (uint32_t)FY * ay)
  GRAD(a->iz, b->iz, c->iz)
  const float zs = ZSCALE * 32768.0f;
  WHOLE(a->iz, zs, r.z, r.zx, r.zy);
  r.deep = zhi > zlo * (small ? 1.16f : 1.05f);
  if (r.deep) {
    GRAD(a->u * a->iz, b->u * b->iz, c->u * c->iz) r.ux.f = gx, r.uy.f = gy, r.u.f = a->u * a->iz + gx * fx + gy * fy;
    GRAD(a->v * a->iz, b->v * b->iz, c->v * c->iz) r.vx = gx, r.vy = gy, r.v = a->v * a->iz + gx * fx + gy * fy;
    GRAD(a->l * a->iz, b->l * b->iz, c->l * c->iz) r.lx.f = gx, r.ly.f = gy, r.l.f = a->l * a->iz + gx * fx + gy * fy;
  } else {
    int32_t u, ux, uy, v, vx, vy;
    const float k = small ? 512 : 1024;  // a mip has half the texels
    GRAD(a->u, b->u, c->u) WHOLE(a->u, k, u, ux, uy);
    GRAD(a->v, b->v, c->v) WHOLE(a->v, k, v, vx, vy);
    r.u.i = (int32_t)(((uint32_t)u << 16) + (uint32_t)v), r.ux.i = (int32_t)(((uint32_t)ux << 16) + (uint32_t)vx), r.uy.i = (int32_t)(((uint32_t)uy << 16) + (uint32_t)vy);
    GRAD(a->l, b->l, c->l) WHOLE(a->l, 65536.0f, r.l.i, r.lx.i, r.ly.i);
  }
  r.t = t, r.kind = kind, r.small = small;
  t_top[at] = top, t_bot[at] = bot, t_key[at] = key;
}

static void TV_FAST polygon(TV *p, const float (*uv)[2], int n, const uint8_t *t, int kind, int key, bool small) {
  // The light of four corners is rarely quite flat: a little is evened out, more — the quad goes as two triangles
  const float warp = (p[0].l - p[1].l + p[2].l - p[3].l) * 0.25f;
  const bool whole = fabsf(warp) < 0.45f;
  if (whole) p[0].l -= warp, p[1].l += warp, p[2].l -= warp, p[3].l += warp;
  PV o[6];
  int m = 0;
  for (int i = 0; i < n; i++) {
    const TV &a = p[i], &b = p[(i + 1) % n];
    const float *ua = uv[i], *ub = uv[(i + 1) % n];
    auto put = [&](float x, float y, float z, float u, float v, float l) {
      const float iz = rcp(z);
      o[m++] = {TW / 2 + x * iz * FOCAL, TH / 2 - y * iz * FOCAL, iz, u, v, l};
    };
    if (a.z >= ZNEAR) put(a.x, a.y, a.z, ua[0], ua[1], a.l);
    if ((a.z >= ZNEAR) != (b.z >= ZNEAR)) {
      const float k = (ZNEAR - a.z) * rcp(b.z - a.z);
      put(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, ZNEAR, ua[0] + (ub[0] - ua[0]) * k, ua[1] + (ub[1] - ua[1]) * k, a.l + (b.l - a.l) * k);
    }
  }
  if (m < 3) return;
  if (whole) return emit(o, m, t, kind, key, small);
  for (int i = 2; i < m; i++) {
    const PV f[3] = {o[0], o[i - 1], o[i]};
    emit(f, 3, t, kind, key, small);
  }
}

static struct { V3 p; float cy, sy, cp, sp; } eye;
static inline V3 view(V3 p) {
  const float x = p.x - eye.p.x, y = p.y - eye.p.y, z = p.z - eye.p.z, f = x * eye.sy + z * eye.cy;
  return v3(x * eye.cy - z * eye.sy, y * eye.cp - f * eye.sp, f * eye.cp + y * eye.sp);
}
static const float side = (TW / 2 + 1) / FOCAL;

static void look(const Cam &c) {  // a frame begins
  eye = {c.p, cosf(c.yaw), sinf(c.yaw), cosf(c.pitch), sinf(c.pitch)};
  n_tri = 0, quad_next = 0;
}

static void TV_FAST frame_sort() {
  if (n_tri > MAX_T) n_tri = MAX_T;
  // Near to far, then what is drawn over
  static uint16_t cnt[257];
  memset(cnt, 0, sizeof cnt);
  const int nt = n_tri;
  for (int i = 0; i < nt; i++) cnt[t_key[i] + 1]++;
  for (int i = 0; i < 256; i++) cnt[i + 1] += cnt[i];
  for (int i = 0; i < nt; i++) t_order[cnt[t_key[i]]++] = i;
}

static uint32_t px_tested[2], spans[2];
#define TEXEL(uv) (uv >> 26 | (uv >> 4 & 0xFC0))
#define TEXEL_S(uv) ((uv >> 26 & 31) | (uv >> 5 & 0x3E0))

static void (*backdrop)(int y0, uint16_t *col);  // what is behind everything (none — black)

// Rows y0 to y0 + BAND: col and zb hold just them
static void TV_FAST band(int y0, uint16_t *col, uint16_t *zb, int core) {
  // (not const: constants would live in flash)
  static float inv[17] = {0, 1, 1 / 2.f, 1 / 3.f, 1 / 4.f, 1 / 5.f, 1 / 6.f, 1 / 7.f, 1 / 8.f, 1 / 9.f, 1 / 10.f, 1 / 11.f, 1 / 12.f, 1 / 13.f, 1 / 14.f, 1 / 15.f, 1 / 16.f};
  static uint16_t dith[4][4] = {{0x0000, 0x8000, 0x2000, 0xA000}, {0xC000, 0x4000, 0xE000, 0x6000}, {0x3000, 0xB000, 0x1000, 0x9000}, {0xF000, 0x7000, 0xD000, 0x5000}};
  memset(zb, 0, TW * BAND * 2);
  if (backdrop) backdrop(y0, col);
  else memset(col, 0, TW * BAND * 2);
  const int y1 = y0 + BAND, nt = n_tri;
  const uint16_t *cm = cmap;
  uint32_t tested = 0, n_span = 0;
  int32_t xl[BAND], xr[BAND];
  for (int oi = 0; oi < nt; oi++) {
    const int ti = t_order[oi], ye = t_bot[ti] < y1 ? t_bot[ti] : y1, ys = t_top[ti] > y0 ? t_top[ti] : y0;
    if (ys >= ye) continue;
    const Poly &r = tri[ti];
    for (int i = 0; i < r.n; i++) {  // where each row begins and ends
      const Edge &e = r.e[i];
      const int a = e.top > ys ? e.top : ys, b = e.bot < ye ? e.bot : ye;
      if (a >= b) continue;
      int32_t x = (int32_t)((uint32_t)e.x + (uint32_t)e.dx * (a - e.top));
      const int32_t dx = e.dx;
      int32_t *o = (e.right ? xr : xl) + (a - y0);
      for (int y = a; y < b; y++) *o++ = x >> 16, x = (int32_t)((uint32_t)x + (uint32_t)dx);
    }
    const uint32_t zx = r.zx, zy = r.zy;
    uint32_t zr = (uint32_t)r.z + zy * ys;
    const uint8_t *t = r.t;
    const int kind = r.kind == K_SOLID && r.small ? K_SMALL : r.kind;
    const bool deep = r.deep;
    const Num u0 = r.u, ux = r.ux, uy = r.uy, l0 = r.l, lx = r.lx, ly = r.ly;
    const float v0 = r.v, vx = r.vx, vy = r.vy;
    uint32_t ur = (uint32_t)u0.i + (uint32_t)uy.i * ys, lr = (uint32_t)l0.i + (uint32_t)ly.i * ys;
    for (int y = ys; y < ye; y++, zr += zy, ur += uy.i, lr += ly.i) {
      int x = xl[y - y0], xe = xr[y - y0];
      if (x < 0) x = 0;
      if (xe > TW) xe = TW;
      if (x >= xe) continue;
      tested += xe - x, n_span++;
      uint16_t *c = col + (y - y0) * TW + x, *zz = zb + (y - y0) * TW + x;
      const uint16_t *dt = dith[y & 3];
      uint32_t zi = zr + zx * x, uv, duv;
      int32_t li, dl;
      float z = 0, w, u = 0, v = 0, l = 0;
      int32_t ui = 0, vi = 0;
      if (deep) {
        z = (float)(int32_t)zi * ZBACK;
        u = u0.f + uy.f * y + ux.f * x, v = v0 + vy * y + vx * x, l = l0.f + ly.f * y + lx.f * x;
        w = rcp(fmax2(z, 1e-4f));
        const float k = kind == K_SMALL ? 32768 : 65536;
        ui = toi(u * w * k), vi = toi(v * w * k), li = toi(l * w * 65536);
      } else {
        uv = ur + (uint32_t)ux.i * x, duv = ux.i, li = (int32_t)(lr + (uint32_t)lx.i * x), dl = lx.i;
      }
      while (x < xe) {
        int n = xe - x;
        int32_t u2 = 0, v2 = 0, l2 = 0;
        if (deep) {
          if (n > 16) n = 16;
          const int g = x + n < xe ? n : n - 1;  // the last run ends on its last pixel: past the edge 1/z may turn over
          z += (float)(int32_t)zx * ZBACK * g, u += ux.f * g, v += vx * g, l += lx.f * g;
          w = rcp(fmax2(z, 1e-4f));
          const float k = kind == K_SMALL ? 32768 : 65536;
          u2 = toi(u * w * k), v2 = toi(v * w * k), l2 = toi(l * w * 65536);
          int32_t du, dv;
          if (g == 16) du = (u2 - ui) >> 4, dv = (v2 - vi) >> 4, dl = (l2 - li) >> 4;
          else du = (int32_t)((u2 - ui) * inv[g]), dv = (int32_t)((v2 - vi) * inv[g]), dl = (int32_t)((l2 - li) * inv[g]);
          uv = ((uint32_t)(ui >> 6) << 16) + (uint32_t)(vi >> 6), duv = ((uint32_t)(du >> 6) << 16) + (uint32_t)(dv >> 6);
        }
        const int e = x + n;
        int32_t lk = li < 0 ? 0 : li > 62 << 16 ? 62 << 16 : li;
#define SPAN(TX)                                                          \
  for (; x < e; x++, c++, zz++) {                                         \
    const uint32_t q = zi >> 15;                                          \
    if (q > *zz) {                                                        \
      *zz = q;                                                            \
      *c = cm[((lk + dt[x & 3]) >> 8 & 0x3F00) | t[TX(uv)]];              \
    }                                                                     \
    zi += zx, uv += duv, lk += dl;                                        \
  }
        if (kind == K_SMALL) {
          SPAN(TEXEL_S)
        } else if (kind == K_SOLID) {
          SPAN(TEXEL)
        } else if (kind == K_KEYED) {
          for (; x < e; x++, c++, zz++) {
            const uint32_t q = zi >> 15;
            const uint8_t k = t[TEXEL(uv)];
            if (k && q > *zz) *zz = q, *c = cm[(lk >> 8 & 0x3F00) | k];
            zi += zx, uv += duv, lk += dl;
          }
        } else if (kind == K_DARK) {  // a shadow: what is there, at half light
          for (; x < e; x++, c++, zz++) {
            if (zi >> 15 > *zz && t[TEXEL(uv)]) *c = (*c & 0xF7DE) >> 1;
            zi += zx, uv += duv;
          }
        } else {
          const int power = lk >> 16;
          for (; x < e; x++, c++, zz++) {
            if (zi >> 15 > *zz) {
              const int lit = t[TEXEL(uv)] * power + (dt[x & 3] >> 10);
              if (lit > 63) {
                const uint32_t p = *c;
                const uint32_t rr = (p >> 11) + (lit >> 6), gg = (p >> 5 & 63) + (lit * 9 >> 9), bb = (p & 31) + (lit >> 8);
                *c = (uint16_t)((rr > 31 ? 31 : rr) << 11 | (gg > 63 ? 63 : gg) << 5 | (bb > 31 ? 31 : bb));
              }
            }
            zi += zx, uv += duv;
          }
        }
        ui = u2, vi = v2, li = l2;
      }
    }
  }
  px_tested[core] += tested, spans[core] += n_span;
}

// ---------- Over the picture ----------
// (into a band: rows y0 to y0 + BAND)
static void text(uint16_t *col, int y0, int x, int y, const char *s, uint16_t color, int k = 1) {
  if (y + 8 * k <= y0 || y >= y0 + BAND) return;
  auto put = [&](int px, int py, uint16_t c) { if (py >= y0 && py < y0 + BAND && px >= 0 && px < TW) col[(py - y0) * TW + px] = c; };
  int from = 0, to = 7;  // the letters' rows that touch the band
  while (from < 7 && y + from * k + k < y0) from++;
  while (to > from && y + (to - 1) * k >= y0 + BAND) to--;
  for (; *s; s++, x += 6 * k) {
    const int g = glyph_of(*s);
    if (g < 0) continue;
    for (int cx = 0; cx < 5; cx++)
      for (int cy = from; cy < to; cy++)
        if (font5[g][cx] >> cy & 1)
          for (int i = 0; i < k * k; i++) put(x + cx * k + i % k + 1, y + cy * k + i / k + 1, 0);
    for (int cx = 0; cx < 5; cx++)
      for (int cy = from; cy < to; cy++)
        if (font5[g][cx] >> cy & 1)
          for (int i = 0; i < k * k; i++) put(x + cx * k + i % k, y + cy * k + i / k, color);
  }
}
static void ring(uint16_t *col, int y0, int cx, int cy, int r0, int r1) {  // half light between two radii
  for (int y = cy - r1 < y0 ? y0 : cy - r1; y <= cy + r1 && y < y0 + BAND; y++)
    for (int x = cx - r1 < 0 ? 0 : cx - r1; x <= cx + r1 && x < TW; x++) {
      const int d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
      uint16_t &p = col[(y - y0) * TW + x];
      if (d <= r1 * r1 && d >= r0 * r0) p = (uint16_t)(((p & 0xF7DE) >> 1) + ((0xFFDC & 0xF7DE) >> 1));
    }
}
