// Рисование Halo: фигуры со сглаженными краями, кольца, текст и значки — прямо в DMA-буфер пачки.
//
// Правила скорости (замеры — docs/smooth-motion.md, раздел 17; docs/wear-motion.md, раздел 13):
//   * середина фигуры — заливкой (по два пикселя за запись), по пикселю считаем только край;
//   * корень — один на строку для границ, на пиксель — только у края (~20 тактов, halo_sqrt);
//   * пиксель закрыт целиком — пишем цвет сразу, смешиваем только полупрозрачные;
//   * всё обрезается по своей части пачки (hb.x0..hb.x1, строки hb.y…): другую часть рисует другое ядро.
#include "halo_internal.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#pragma GCC optimize("O3", "fast-math")

static inline int ceil_i(float x) {
  return -halo_floor(-x);
}

// ---------- Цвет на экране: 565 с узором ----------
// У экрана 16 бит на пиксель: у R и B по 32 уровня, у G — 64. Тёмный цвет при плавном затемнении меняет не только
// яркость, но и оттенок: каналы переходят на ступеньку ниже в разные моменты (карточка 0x2E3034 от 1 до 0,5 проходит
// 12 цветов — серый, синеватый, бирюзовый, зеленоватый…; так было и в WearKit). Поэтому заливки — узором 4×4 (Байер)
// из двух соседних уровней: средний цвет точный, оттенок не прыгает. Края фигур и текста — ближайшим уровнем
static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
// 0..255 → уровень 565 × 16 (дробь — 4 бита). Уровень — как при урезании (v >> 3, v >> 2): цвета, которые ровно
// попадают в уровни экрана (кратные 8 и 4 — так подобраны цвета интерфейса), рисуются ровно, без узора
static inline int lv5(int v) {
  return min(v << 1, 31 * 16);
}
static inline int lv6(int v) {
  return min(v << 2, 63 * 16);
}

struct Paint {  // цвет для одного вызова: в формате дисплея и по каналам 565, прозрачность 0..256
  uint16_t c;
  int r5, g6, b5, A;    // ближайший уровень по каналам; прозрачность
  const uint16_t *lut;  // маски на сплошном фоне: 16 уровней маски → готовые цвета (nullptr — смешивать)
  int r16, g16, b16;    // точный цвет в уровнях 565 × 16 — для узора
  bool dith;            // цвета нет среди уровней 565: заливка — узором
  int a5;               // полупрозрачная заливка: прозрачность 0..32
  uint32_t fa;          // и цвет × прозрачность в полях 0x07E0F81F, точно (в 1/32 уровня)
};
static inline Paint paint(uint32_t rgb, float alpha) {
  Paint P;
  P.r16 = lv5(rgb >> 16 & 255), P.g16 = lv6(rgb >> 8 & 255), P.b16 = lv5(rgb & 255);
  P.r5 = (P.r16 + 8) >> 4, P.g6 = (P.g16 + 8) >> 4, P.b5 = (P.b16 + 8) >> 4;
  P.c = HALO_PX((P.r5 << 11) | (P.g6 << 5) | P.b5);
  P.A = (int)(halo_clamp01(alpha) * 256 + 0.5f), P.lut = nullptr;
  P.dith = ((P.r16 | P.g16 | P.b16) & 15) != 0;
  P.a5 = (P.A + 4) >> 3;
  P.fa = ((P.b16 * P.a5 + 8) >> 4) | ((P.r16 * P.a5 + 8) >> 4) << 11 | ((P.g16 * P.a5 + 8) >> 4) << 21;
  return P;
}
static inline void put(uint16_t *p, const Paint &P, int a) {  // a — 0..256 (уже с прозрачностью P)
  if (a >= 256) *p = P.c;
  else if (a > 0) halo_blend(p, P.r5, P.g6, P.b5, a);
}

// Сплошная заливка узором: в строке y цвет повторяется через 4 пикселя — два слова по два пикселя
static inline void dith_span(uint16_t *row, int y, int x0, int x1, const Paint &P) {
  if (x0 > x1) return;
  const uint8_t *t = BAYER[y & 3];
  uint16_t col[4];
  for (int i = 0; i < 4; i++)
    col[i] = HALO_PX(min(31, (P.r16 + t[i]) >> 4) << 11 | min(63, (P.g16 + t[i]) >> 4) << 5 |
                               min(31, (P.b16 + t[i]) >> 4));
  int x = x0;
#ifdef HALO_S3_SIMD
  if (x1 - x0 >= HALO_SET_LONG)
    return halo_set_span(row + x0, x1 - x0 + 1, col[x & 3] | (uint32_t)col[(x + 1) & 3] << 16,
                         col[(x + 2) & 3] | (uint32_t)col[(x + 3) & 3] << 16);
#endif
  if ((uintptr_t)(row + x) & 2) row[x] = col[x & 3], x++;
  const uint32_t w0 = col[x & 3] | (uint32_t)col[(x + 1) & 3] << 16;
  const uint32_t w1 = col[(x + 2) & 3] | (uint32_t)col[(x + 3) & 3] << 16;
  uint32_t *q = (uint32_t *)(row + x);
  int n = (x1 + 1 - x) >> 1;
  for (; n >= 4; n -= 4, q += 4) q[0] = w0, q[1] = w1, q[2] = w0, q[3] = w1;
  if (n >= 2) q[0] = w0, q[1] = w1, q += 2, n -= 2;
  if (n) *q = w0;
  if ((x1 + 1 - x) & 1) row[x1] = col[x1 & 3];
}

// halo_span for what may be long
static inline void span(uint16_t *row, int x0, int x1, uint16_t c) {
#ifdef HALO_S3_SIMD
  if (x1 - x0 >= HALO_SET_LONG) return halo_set_span(row + x0, x1 - x0 + 1, c | (uint32_t)c << 16, c | (uint32_t)c << 16);
#endif
  halo_span(row, x0, x1, c);
}
#ifdef HALO_S3_SIMD
void HALO_HOT halo_set_span(uint16_t *p, int n, uint32_t w0, uint32_t w1) {
  if (n <= 0) return;
  if ((uintptr_t)p & 2) {  // (to a whole word: the pattern moves on by a pixel)
    *p++ = (uint16_t)w0, n--;
    const uint32_t a = w0 >> 16 | w1 << 16;
    w1 = w1 >> 16 | w0 << 16, w0 = a;
  }
  uint32_t *q = (uint32_t *)p;
  for (; n >= 2 && ((uintptr_t)q & 15); n -= 2) {
    *q++ = w0;
    const uint32_t a = w0;
    w0 = w1, w1 = a;
  }
  if (const int blocks = n >> 3) halo_s3_set((uint16_t *)q, blocks, w0, w1), q += blocks * 4, n &= 7;
  if (n >= 4) q[0] = w0, q[1] = w1, q += 2, n -= 4;
  if (n >= 2) *q++ = w0, n -= 2, w0 = w1;
  if (n > 0) *(uint16_t *)q = (uint16_t)w0;
}
#endif

// Полупрозрачная заливка: пиксель 565 растянут в 32 бита (между каналами зазоры), и все три канала смешиваются одним
// умножением. Прозрачность — 32 ступени (у R и B всё равно по 5 бит); вместо округления — порог узора 4×4: без скачков
// оттенка. The pixel is taken as it lies in memory: in the panel's byte order c | c << 16 holds R at 3–7, the whole G at
// 13–18 and B at 24–28, each with room for its product — the two byte swaps were 8 of the 23 instructions a pixel
// (1 Jan 2027; the map's fade does the same, gpsmap.h). On the S3 a long run goes 16 pixels at once: halo_s3_simd.h
#define HALO_MIX_LONG 31  // (x1 − x0: from here on the vector loop pays for its setup)
#define MIX_SWAP (HALO_PX((uint16_t)0x00FF) == 0xFF00)
static inline __attribute__((always_inline)) uint16_t mix_px(uint32_t c, uint32_t na, uint32_t f) {
  uint32_t d;
  if constexpr (MIX_SWAP) d = (((c | c << 16) & 0x1F07E0F8u) >> 3) * na + f, d = d >> 2 & 0x1F07E0F8u;
  else d = ((c | c << 16) & 0x07E0F81Fu) * na + f, d = d >> 5 & 0x07E0F81Fu;
  return (uint16_t)(d | d >> 16);
}
#define MIX_UNIT (MIX_SWAP ? 1u | 1u << 10 | 1u << 21 : 1u | 1u << 11 | 1u << 21)  // (1/32 of a level in each channel, as mix_px holds them)
#ifdef HALO_S3_SIMD
// The thresholds of BAYER (2 · b + 1) in eight lanes: [row & 3][first column & 3]
#define MIX_8(a, b, c, d) {a * 2 + 1, b * 2 + 1, c * 2 + 1, d * 2 + 1, a * 2 + 1, b * 2 + 1, c * 2 + 1, d * 2 + 1}
#define MIX_ROW(a, b, c, d) {MIX_8(a, b, c, d), MIX_8(b, c, d, a), MIX_8(c, d, a, b), MIX_8(d, a, b, c)}
alignas(16) static const uint16_t MIX_T[4][4][8] = {MIX_ROW(0, 8, 2, 10), MIX_ROW(12, 4, 14, 6), MIX_ROW(3, 11, 1, 9), MIX_ROW(15, 7, 13, 5)};
static void HALO_HOT mix_blocks(uint16_t *p, int blocks, const HaloMixK &K) {
  halo_s3_mix(p, blocks, &K);
}
static void HALO_HOT mix_long(uint16_t *row, int y, int x, int x1, uint32_t na, uint32_t fa, uint32_t base) {
  const uint8_t *const t = BAYER[y & 3];
  for (; (uintptr_t)(row + x) & 15; x++) row[x] = mix_px(row[x], na, base + t[x & 3] * (MIX_UNIT * 2));
  HaloMixK K;
  halo_s3_mix_set(K, na, fa >> 11 & 0x3FF, fa >> 21, fa & 0x7FF, MIX_T[y & 3][x & 3]);
  const int blocks = (x1 + 1 - x) >> 4;
  mix_blocks(row + x, blocks, K);
  x += blocks * 16;
  const int left = x1 + 1 - x;
  if (left >= 6) {  // (the end of the row: aside, a whole block of it, and only its own pixels back)
    alignas(16) uint16_t end[16];
    const uint32_t *from = (const uint32_t *)(row + x);
    for (int i = 0; i < left >> 1; i++) ((uint32_t *)end)[i] = from[i];
    if (left & 1) end[left - 1] = row[x1];
    mix_blocks(end, 1, K);
    for (int i = 0; i < left >> 1; i++) ((uint32_t *)(row + x))[i] = ((uint32_t *)end)[i];
    if (left & 1) row[x1] = end[left - 1];
    return;
  }
  for (; x <= x1; x++) row[x] = mix_px(row[x], na, base + t[x & 3] * (MIX_UNIT * 2));
}
#endif
void HALO_HOT halo_mix_span(uint16_t *row, int y, int x0, int x1, uint32_t na, uint32_t fa) {
  const uint32_t base = (MIX_SWAP ? (fa >> 11 & 0x3FF) | fa >> 21 << 10 | fa << 21 : fa) + MIX_UNIT;  // (the lowest threshold in it)
#ifdef HALO_S3_SIMD
  if (x1 - x0 >= HALO_MIX_LONG) return mix_long(row, y, x0, x1, na, fa, base);
#endif
  const uint8_t *const t = BAYER[y & 3];
  int x = x0;
#ifndef HALO_S3_SIMD  // (the S3 comes here with short runs only: four at a time is not worth its memory)
  if (x1 - x0 >= 7) {
    const uint32_t f0 = base + t[x & 3] * (MIX_UNIT * 2), f1 = base + t[(x + 1) & 3] * (MIX_UNIT * 2);
    const uint32_t f2 = base + t[(x + 2) & 3] * (MIX_UNIT * 2), f3 = base + t[(x + 3) & 3] * (MIX_UNIT * 2);
    uint16_t *p = row + x;
    for (; x + 3 <= x1; x += 4, p += 4)
      p[0] = mix_px(p[0], na, f0), p[1] = mix_px(p[1], na, f1), p[2] = mix_px(p[2], na, f2), p[3] = mix_px(p[3], na, f3);
  }
#endif
  for (; x <= x1; x++) row[x] = mix_px(row[x], na, base + t[x & 3] * (MIX_UNIT * 2));
}
static inline void fill(uint16_t *row, int y, int x0, int x1, const Paint &P) {
  if (P.A >= 256) {
    if (P.dith) dith_span(row, y, x0, x1, P);
    else span(row, x0, x1, P.c);
    return;
  }
#ifdef HALO_FAST_VEIL
  if (x0 <= x1) halo_fast_veil(row + x0, x1 - x0 + 1, P.c, P.A);
  return;
#endif
  halo_mix_span(row, y, x0, x1, 32 - P.a5, P.fa);  // (a black one over black: 0 stays 0 — 31 of 32 at most)
}

void HALO_HOT halo_rect(int x0, int y0, int x1, int y1, uint32_t rgb) {
  x0 = max(x0, hb.x0), x1 = min(x1, hb.x1), y0 = max(y0, hb.y), y1 = min(y1, hb.y + hb.rows - 1);
  const uint16_t c = halo_565(rgb);
  for (int y = y0; y <= y1; y++) span(halo_row(y), x0, x1, c);
}

// ---------- Круг ----------
void HALO_HOT halo_circle(float cx, float cy, float r, uint32_t rgb, float alpha) {
  if (r <= 0 || !halo_hits(cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1)) return;
  const Paint P = paint(rgb, alpha);
  const int ya = max(hb.y, halo_floor(cy - r - 1)), yb = min(hb.y + hb.rows - 1, ceil_i(cy + r + 1));
  const float ro2 = (r + 0.5f) * (r + 0.5f), ri = r - 0.5f, r2 = r * r, inv2r = 0.5f / r;
  for (int y = ya; y <= yb; y++) {
    const float dy = y + 0.5f - cy, dy2 = dy * dy;
    if (dy2 >= ro2) continue;
    uint16_t *row = halo_row(y);
    const float ho = halo_sqrt(ro2 - dy2);
    const int xa = max(hb.x0, ceil_i(cx - ho - 0.5f)), xb = min(hb.x1, halo_floor(cx + ho - 0.5f));
    int xi0 = xb + 1, xi1 = xb;  // внутри — целиком
    if (fabsf(dy) < ri) {
      const float hi = halo_sqrt(ri * ri - dy2);
      xi0 = max(xa, ceil_i(cx - hi - 0.5f)), xi1 = min(xb, halo_floor(cx + hi - 0.5f));
    }
    for (int x = xa; x <= xb; x++) {
      if (x == xi0 && xi0 <= xi1) {
        fill(row, y, xi0, xi1, P);
        x = xi1;
        continue;
      }
      const float dx = x + 0.5f - cx, cov = (r2 - dx * dx - dy2) * inv2r + 0.5f;  // край без корня
      put(row + x, P, (int)(halo_clamp01(cov) * P.A));
    }
  }
}

// ---------- Прямоугольник со своим радиусом у каждого угла (12 дек 2026: плитки и кнопки по изгибу стекла 2.06) ----------
// r[0..3] — левый верхний, правый верхний, правый нижний, левый нижний; радиус может быть больше половины стороны
// (большой угол по стеклу у низкой кнопки): точка внутри, если она внутри рамки и внутри круга каждого угла, в чью
// зону попала. Середина строки — заливкой, по пикселю — только края и углы
static inline float rrect4_d(float px, float py, float x0, float y0, float x1, float y1, const float *r) {
  float d = fmaxf(fmaxf(x0 - px, px - x1), fmaxf(y0 - py, py - y1));
  const float cx[4] = {x0 + r[0], x1 - r[1], x1 - r[2], x0 + r[3]}, cy[4] = {y0 + r[0], y0 + r[1], y1 - r[2], y1 - r[3]};
  for (int k = 0; k < 4; k++) {
    if (r[k] <= 0) continue;
    const bool in_x = k == 0 || k == 3 ? px < cx[k] : px > cx[k], in_y = k < 2 ? py < cy[k] : py > cy[k];
    if (in_x && in_y) {
      const float dx = px - cx[k], dy = py - cy[k];
      d = fmaxf(d, halo_sqrt(dx * dx + dy * dy) - r[k]);
    }
  }
  return d;
}
// Where a row's left side starts at height yy: the straight side, or the arc of a left corner whose zone yy is in
static inline float rrect4_side(float yy, float x0, float y0, float y1, float ra, float rb, bool left) {
  float b = 0;  // how far in from the side
  if (ra > 0 && yy < y0 + ra) {
    const float dy = y0 + ra - fmaxf(yy, y0), t = ra * ra - dy * dy;
    b = fmaxf(b, ra - (t > 0 ? halo_sqrt(t) : 0));
  }
  if (rb > 0 && yy > y1 - rb) {
    const float dy = fminf(yy, y1) - (y1 - rb), t = rb * rb - dy * dy;
    b = fmaxf(b, rb - (t > 0 ? halo_sqrt(t) : 0));
  }
  return left ? x0 + b : x0 - b;
}
void halo_rrect4(  // (not HALO_HOT: a few plates a frame — 4.5 KB of IRAM on every S3 is not worth it)
    float x0, float y0, float x1, float y1, const float *r, uint32_t rgb, float alpha) {
  if (x1 <= x0 || y1 <= y0 || !halo_hits(x0 - 1, y0 - 1, x1 + 1, y1 + 1)) return;
  const Paint P = paint(rgb, alpha);
  const int ya = max(hb.y, halo_floor(y0)), yb = min(hb.y + hb.rows - 1, ceil_i(y1) - 1);
  const int xa = max(hb.x0, halo_floor(x0)), xb = min(hb.x1, ceil_i(x1) - 1);
  if (xa > xb) return;
  for (int y = ya; y <= yb; y++) {
    const float py = y + 0.5f;
    uint16_t *row = halo_row(y);
    if (py - 0.5f < y0 || py + 0.5f > y1) {  // a row of the top or bottom edge: every pixel
      for (int x = xa; x <= xb; x++)
        put(row + x, P, (int)(halo_clamp01(0.5f - rrect4_d(x + 0.5f, py, x0, y0, x1, y1, r)) * P.A));
      continue;
    }
    // the sides at the row's top and bottom: between them — the edge's pixels; outside — nothing; inside — a fill
    const float la = rrect4_side(py - 0.5f, x0, y0, y1, r[0], r[3], true), lb = rrect4_side(py + 0.5f, x0, y0, y1, r[0], r[3], true);
    const float ra = rrect4_side(py - 0.5f, x1, y0, y1, r[1], r[2], false), rb = rrect4_side(py + 0.5f, x1, y0, y1, r[1], r[2], false);
    const int l0 = max(xa, halo_floor(fminf(la, lb)) - 1), l1 = min(xb, ceil_i(fmaxf(la, lb)));
    const int r0 = max(xa, halo_floor(fminf(ra, rb)) - 1), r1 = min(xb, ceil_i(fmaxf(ra, rb)));
    if (l1 >= r0 - 1) {  // (a narrow row: the edges meet)
      for (int x = l0; x <= r1; x++)
        put(row + x, P, (int)(halo_clamp01(0.5f - rrect4_d(x + 0.5f, py, x0, y0, x1, y1, r)) * P.A));
      continue;
    }
    for (int x = l0; x <= l1; x++) put(row + x, P, (int)(halo_clamp01(0.5f - rrect4_d(x + 0.5f, py, x0, y0, x1, y1, r)) * P.A));
    if (max(l1 + 1, xa) <= min(r0 - 1, xb)) fill(row, y, max(l1 + 1, xa), min(r0 - 1, xb), P);
    for (int x = r0; x <= r1; x++) put(row + x, P, (int)(halo_clamp01(0.5f - rrect4_d(x + 0.5f, py, x0, y0, x1, y1, r)) * P.A));
  }
}

// ---------- Прямоугольник со скруглёнными углами (края x0..x1, y0..y1 — дробные) ----------
static inline float rrect_cov(float px, float py, float cx, float cy, float hw, float hh, float r, float inv2r) {
  const float qx = fabsf(px - cx) - (hw - r), qy = fabsf(py - cy) - (hh - r);
  float d;
  if (qx > 0 && qy > 0) {  // в углу: рядом с окружностью d − r ≈ (d² − r²)/2r — без корня (у малых углов — корень)
    const float d2 = qx * qx + qy * qy;
    d = r >= 8 ? (d2 - r * r) * inv2r : halo_sqrt(d2) - r;
  } else {
    d = fmaxf(qx, qy) - r;
  }
  return halo_clamp01(0.5f - d);
}

void HALO_HOT halo_rrect(float x0, float y0, float x1, float y1, float r, uint32_t rgb, float alpha) {
  if (x1 <= x0 || y1 <= y0 || !halo_hits(x0 - 1, y0 - 1, x1 + 1, y1 + 1)) return;
  const Paint P = paint(rgb, alpha);
  const float hw = (x1 - x0) / 2, hh = (y1 - y0) / 2, cx = x0 + hw, cy = y0 + hh;
  r = fminf(r, fminf(hw, hh));
  const float inv2r = 0.5f / fmaxf(r, 0.5f);
  const int ya = max(hb.y, halo_floor(y0)), yb = min(hb.y + hb.rows - 1, ceil_i(y1) - 1);
#ifdef HALO_TALL_BANDS
  // A tall narrow band (the port draws columns: the 2.06 held wide) inside the straight middle of the shape — every row
  // is the same across it, the same pixels as below without the corners' roots on every row: a span where the rows
  // below fill it, else one cover a row (as rrect_cov gives each of those pixels). A pill's every row is a corner's:
  // the shade's sliders in columns cost 27 ms a frame, 3.9 in rows (bench cols, 26 Nov 2026)
  if (hb.x0 >= ceil_i(x0 + r) + 1 && hb.x1 <= halo_floor(x1 - r) - 2) {
    const float c_top = y0 + r, c_bot = y1 - r;
    // An opaque row: the 4 rows' patterns (dith_span's colors) once a call, a row — its 32-bit stores (a band's row is
    // 16 px: the pattern's setup on every row cost more than the row)
    const bool solid = P.A >= 256;
    uint16_t pc[4][4];
    for (int k = 0; solid && k < 4; k++)
      for (int i = 0; i < 4; i++)
        pc[k][i] = P.dith ? HALO_PX(min(31, (P.r16 + BAYER[k][i]) >> 4) << 11 | min(63, (P.g16 + BAYER[k][i]) >> 4) << 5 |
                                    min(31, (P.b16 + BAYER[k][i]) >> 4))
                          : P.c;
    for (int y = ya; y <= yb; y++) {
      const float py = y + 0.5f;
      uint16_t *row = halo_row(y);
      const float d_a = py - 0.5f < c_top ? c_top - (py - 0.5f) : py + 0.5f > c_bot ? (py + 0.5f) - c_bot : 0;
      const float d_b = py + 0.5f < c_top ? c_top - (py + 0.5f) : py - 0.5f > c_bot ? (py - 0.5f) - c_bot : 0;
      if (py - 0.5f >= y0 && py + 0.5f <= y1 && fmaxf(d_a, d_b) < r) {
        if (!solid) {
          fill(row, y, hb.x0, hb.x1, P);
          continue;
        }
        const uint16_t *c = pc[y & 3];
        int x = hb.x0;
        if ((uintptr_t)(row + x) & 2) row[x] = c[x & 3], x++;
        const uint32_t w0 = c[x & 3] | (uint32_t)c[(x + 1) & 3] << 16, w1 = c[(x + 2) & 3] | (uint32_t)c[(x + 3) & 3] << 16;
        uint32_t *q = (uint32_t *)(row + x);
        int n = (hb.x1 + 1 - x) >> 1;
        for (; n >= 2; n -= 2, q += 2) q[0] = w0, q[1] = w1;
        if (n) *q = w0;
        if ((hb.x1 + 1 - x) & 1) row[hb.x1] = c[hb.x1 & 3];
      } else {
        const int a = (int)(rrect_cov(hb.x0 + 0.5f, py, cx, cy, hw, hh, r, inv2r) * P.A);
        for (int x = hb.x0; x <= hb.x1; x++) put(row + x, P, a);
      }
    }
    return;
  }
  // A tall band holding a side of the shape (or its corners' columns): its rows between the corners are all alike — the
  // side's pixels' covers and the span between them once a call, then a row: the span by its row's pattern and those
  // few pixels, as the loop below would give them without its per-row math (the watch held wide's gallery tiles: 7
  // tiles' sides cost ~3.5 ms a core a frame, 26 Nov 2026). The corners' rows — the loop below
  int sa = max(ya, ceil_i(y0 + r)), sb = min(yb, halo_floor(y1 - r) - 1);
  int ex[6], ea[6], ne = 0, xi0 = 0, xi1 = -1;
  if (sb - sa >= 3) {
    const int xa = max(hb.x0, halo_floor(x0) - 1), xb = min(hb.x1, ceil_i(x1));
    xi0 = max(ceil_i(x0), xa), xi1 = min(halo_floor(x1) - 1, xb);
    for (int x = xa; x <= xb && ne >= 0; x++) {
      if (x == xi0 && xi0 <= xi1) {
        x = xi1;
        continue;
      }
      if (ne == 6) ne = -1;  // (a sliver of a band: the loop below does it)
      else ex[ne] = x, ea[ne++] = (int)(rrect_cov(x + 0.5f, cy, cx, cy, hw, hh, r, inv2r) * P.A);
    }
  }
  if (sb - sa >= 3 && ne >= 0) {
    const bool solid = P.A >= 256;
    uint16_t pc[4][4];
    for (int k = 0; solid && k < 4; k++)
      for (int i = 0; i < 4; i++)
        pc[k][i] = P.dith ? HALO_PX(min(31, (P.r16 + BAYER[k][i]) >> 4) << 11 | min(63, (P.g16 + BAYER[k][i]) >> 4) << 5 |
                                    min(31, (P.b16 + BAYER[k][i]) >> 4))
                          : P.c;
    for (int y = sa; y <= sb; y++) {
      uint16_t *row = halo_row(y);
      for (int k = 0; k < ne; k++) put(row + ex[k], P, ea[k]);
      if (xi0 > xi1) continue;
      if (!solid) {
        fill(row, y, xi0, xi1, P);
        continue;
      }
      const uint16_t *c = pc[y & 3];
      int x = xi0;
      if ((uintptr_t)(row + x) & 2) row[x] = c[x & 3], x++;
      if (x > xi1) continue;
      const uint32_t w0 = c[x & 3] | (uint32_t)c[(x + 1) & 3] << 16, w1 = c[(x + 2) & 3] | (uint32_t)c[(x + 3) & 3] << 16;
      uint32_t *q = (uint32_t *)(row + x);
      int n = (xi1 + 1 - x) >> 1;
      for (; n >= 2; n -= 2, q += 2) q[0] = w0, q[1] = w1;
      if (n) *q = w0;
      if ((xi1 + 1 - x) & 1) row[xi1] = c[xi1 & 3];
    }
  } else {
    sa = yb + 1, sb = yb;  // (none here: the loop below does every row)
  }
#endif
  for (int y = ya; y <= yb; y++) {
#ifdef HALO_TALL_BANDS
    if (y == sa) {  // (the straight rows: done above)
      y = sb;
      continue;
    }
#endif
    const float py = y + 0.5f;
    uint16_t *row = halo_row(y);
    // Граница строки: в зоне углов — по окружности угла (по верхнему и нижнему краю строки: у пологой части угла
    // граница проходит строку наискось через много пикселей — все они по пикселю), иначе — прямые края
    float lx = x0, rx = x1, lx_in = x0, rx_in = x1;
    const float c_top = y0 + r, c_bot = y1 - r;
    const float d_a = py - 0.5f < c_top ? c_top - (py - 0.5f) : py + 0.5f > c_bot ? (py + 0.5f) - c_bot : 0;
    const float d_b = py + 0.5f < c_top ? c_top - (py + 0.5f) : py - 0.5f > c_bot ? (py - 0.5f) - c_bot : 0;
    const float dyc = fmaxf(d_a, d_b), dyc_in = fminf(d_a, d_b);  // дальняя и ближняя к середине части строки
    if (dyc > 0) {
      const float h = halo_sqrt(fmaxf(0, r * r - dyc * dyc)), h_in = halo_sqrt(fmaxf(0, r * r - dyc_in * dyc_in));
      lx = x0 + r - h, rx = x1 - r + h, lx_in = x0 + r - h_in, rx_in = x1 - r + h_in;
    }
    const bool full_row = py - 0.5f >= y0 && py + 0.5f <= y1;
    const int xa = max(hb.x0, halo_floor(fminf(lx, lx_in)) - 1), xb = min(hb.x1, ceil_i(fmaxf(rx, rx_in)));
    int xi0 = ceil_i(fmaxf(lx, lx_in)) + 1, xi1 = halo_floor(fminf(rx, rx_in)) - 2;
    if (!full_row || dyc >= r) xi0 = xb + 1;  // самый верх и низ углов — по пикселю
    // Строка без углов: края прямые — целиком закрыты ровно пиксели между x0 и x1, по пикселю — только крайние (0–2).
    // С запасом в 1–2 пикселя с каждой стороны узкая плашка (полоса графика батареи, 4 px) считалась по пикселю вся:
    // 48 полос — 9,5 мс на ядро при полной перерисовке
    else if (dyc <= 0) xi0 = ceil_i(x0), xi1 = halo_floor(x1) - 1;
    xi0 = max(xi0, xa), xi1 = min(xi1, xb);
    for (int x = xa; x <= xb; x++) {
      if (x == xi0 && xi0 <= xi1) {
        fill(row, y, xi0, xi1, P);
        x = xi1;
        continue;
      }
      put(row + x, P, (int)(rrect_cov(x + 0.5f, py, cx, cy, hw, hh, r, inv2r) * P.A));
    }
  }
}

// ---------- Кнопка у края (EdgeButton) ----------
// Пересечение плашки (скруглённые верхние углы rc, прямые бока ±hw, снизу — далеко за экраном) и эллипса с центром
// (cx, cy): по вертикали — R (низ идёт по кругу экрана), по горизонтали — R − pad (бока — по изгибу экрана с отступом
// pad). Раньше вместо эллипса были два круга R, сдвинутые к середине на pad: бока те же, но внизу они сходились
// остриём — «уголок». Там, где верх плашки встречает эллипс, — тоже был угол: стык скруглён радиусом f (пересечение со
// скруглением, fOpIntersectionRound из hg_sdf). Расстояние до края — у эллипса по приближению k0·(k0 − 1)/k1 (iq);
// закрытое целиком — той же заливкой узором, что у всех фигур (одиночный пиксель ближайшим уровнем 565 у тёмно-серого
// заметно другого оттенка). Не в IRAM: рисуется редко (в конце ленты)
void halo_edge(float cx, float cy, float R, float top, float hw, float rc, float pad, float f, uint32_t rgb, float alpha) {
  const float bot = cy + R, ea = R - pad, eb = R;  // полуоси эллипса: по горизонтали и по вертикали
  if (bot - top < 0.5f || hw <= 0 || ea <= 1 || !halo_hits(cx - hw - 1, top - 1, cx + hw + 1, bot + 1)) return;
  const Paint P = paint(rgb, alpha);
  rc = fminf(rc, fminf(hw, bot - top));
  f = fminf(f, fminf(rc, ea * 0.5f));
  const float ia2 = 1 / (ea * ea), ib2 = 1 / (eb * eb), ct = top + rc;
  const int ya = max(hb.y, halo_floor(top)), yb = min(hb.y + hb.rows - 1, ceil_i(bot));
  for (int y = ya; y <= yb; y++) {
    const float py = y + 0.5f, dy = py - cy, qy = ct - py, dy2a = dy * dy * ib2, dy2b = dy2a * ib2;
    // Расстояние до края (< 0 — внутри) в точке строки на t от середины: плашка ∩ эллипс со скруглением стыка
    auto D = [&](float t) {
      const float qx = t - (hw - rc);
      const float da = qx > 0 && qy > 0 ? halo_sqrt(qx * qx + qy * qy) - rc : fmaxf(qx, qy) - rc;
      const float t2 = t * t * ia2, k0 = halo_sqrt(t2 + dy2a), k1 = halo_sqrt(t2 * ia2 + dy2b);
      const float de = k1 > 1e-9f ? k0 * (k0 - 1) / k1 : -eb;
      const float ua = fmaxf(f + da, 0), ue = fmaxf(f + de, 0);
      return fminf(-f, fmaxf(da, de)) + halo_sqrt(ua * ua + ue * ue);
    };
    // Фигура выпуклая и симметричная: по строке расстояние растёт от середины к краям. Где пиксели закрыты целиком
    // (D ≤ −0,5), — поиском половинным делением (8 шагов), это — заливкой; по пикселю — только край, пока не пусто.
    // Раньше по пикселю считалось всё, что ближе f к краям, — у низкой кнопки почти вся она: кадры по 11 мс на ядро
    float t_full = -1;
    if (D(0) <= -0.5f) {
      float lo = 0, hi = hw + 1;
      for (int i = 0; i < 8; i++) {
        const float m = (lo + hi) * 0.5f;
        if (D(m) <= -0.5f) lo = m;
        else hi = m;
      }
      t_full = lo;
    }
    uint16_t *row = halo_row(y);
    int f0, f1;  // закрытые целиком пиксели
    if (t_full >= 0) f0 = ceil_i(cx - t_full - 0.5f), f1 = halo_floor(cx + t_full - 0.5f);
    else f1 = halo_floor(cx) - 1, f0 = f1 + 1;
    if (max(f0, hb.x0) <= min(f1, hb.x1)) fill(row, y, max(f0, hb.x0), min(f1, hb.x1), P);
    for (int x = max(f1 + 1, hb.x0); x <= hb.x1; x++) {  // правый край
      const float cov = halo_clamp01(0.5f - D(x + 0.5f - cx));
      if (cov <= 0) break;
      if (cov >= 0.999f) fill(row, y, x, x, P);
      else put(row + x, P, (int)(cov * P.A));
    }
    for (int x = min(f0 - 1, hb.x1); x >= hb.x0; x--) {  // левый край
      const float cov = halo_clamp01(0.5f - D(cx - x - 0.5f));
      if (cov <= 0) break;
      if (cov >= 0.999f) fill(row, y, x, x, P);
      else put(row + x, P, (int)(cov * P.A));
    }
  }
}

// ---------- Кольцо с дугой ----------
// По строке: границы кольца — два корня на строку, лучи начала (12 часов) и конца дуги — по одному умножению.
// Середина строки — отрезками нужного цвета (дуга или дорожка), по пикселю — только сглаженные края кольца.
// Концы дуги — круги толщиной с кольцо (halo_circle) поверх. Было 110 тактов на пиксель, по пикселю на всё.
static inline void ring_run(uint16_t *row, int y, int x0, int x1, bool arc, const Paint &P, const Paint &T,
                            bool track) {
  if (x0 > x1) return;
  if (arc) fill(row, y, x0, x1, P);
  else if (track) fill(row, y, x0, x1, T);
}

void HALO_HOT halo_ring(float cx, float cy, float r, float w, float frac, uint32_t rgb, uint32_t track, float alpha) {
  const float ro = r + w / 2, ri = r - w / 2, hw = w / 2;
  if (!halo_hits(cx - ro - 1, cy - ro - 1, cx + ro + 1, cy + ro + 1)) return;
  frac = halo_clamp01(frac);
  const Paint P = paint(rgb, alpha), T = paint(track, alpha);
  const bool has_track = track != 0, none = frac <= 0, all = frac >= 1;
  if (none && !has_track) return;
  // Синус и косинус конца дуги — с запоминанием: кольцо рисуется в каждой пачке на каждом ядре (десятки раз за
  // кадр), а sinf/cosf — сотни тактов из флеша
  static float c_frac[2][4], c_ex[2][4], c_ey[2][4];
  static uint8_t c_next[2];
  const int core = xPortGetCoreID();
  float ex = 0, ey = -1;
  int hit = -1;
  for (int i = 0; i < 4; i++)
    if (c_frac[core][i] == frac + 1) hit = i;  // +1: в пустой таблице нули не совпадут с frac = 0
  if (hit >= 0) ex = c_ex[core][hit], ey = c_ey[core][hit];
  else {
    const float th = frac * 2 * HALO_PI;
    ex = sinf(th), ey = -cosf(th);
    const int i = c_next[core]++ & 3;
    c_frac[core][i] = frac + 1, c_ex[core][i] = ex, c_ey[core][i] = ey;
  }
  const float k = fabsf(ey) > 1e-5f ? ex / ey : 0;
  const float ro5 = (ro + 0.5f) * (ro + 0.5f), ri5 = ri > 0.5f ? (ri - 0.5f) * (ri - 0.5f) : 0;
  const float ro_in = ro > 0.5f ? (ro - 0.5f) * (ro - 0.5f) : 0, ri_in = (ri + 0.5f) * (ri + 0.5f);
  // Край без корня: рядом с окружностью радиуса R расстояние до неё ≈ (d² − R²) / 2R — точно в полосе сглаживания
  const float ro2 = ro * ro, ri2 = ri * ri, inv_o = 0.5f / ro, inv_i = ri > 0.5f ? 0.5f / ri : 0;
  const int ya = max(hb.y, halo_floor(cy - ro - 1)), yb = min(hb.y + hb.rows - 1, ceil_i(cy + ro + 1));
  for (int y = ya; y <= yb; y++) {
    const float dy = y + 0.5f - cy, dy2 = dy * dy;
    if (dy2 >= ro5) continue;
    uint16_t *row = halo_row(y);
    // Дуга на этой строке: отрезок [ia, ib] по dx (центр пикселя − cx); inv — дуга везде, кроме отрезка
    float ia = 1e4f, ib = -1e4f;
    bool inv = false;
    if (all) {
      inv = true;  // кроме пустого отрезка — значит, везде
    } else if (!none) {
      // Луч конца: dx·ey ≥ dy·ex — по одну сторону; решаем относительно dx
      float clo = -1e4f, chi = 1e4f;
      if (fabsf(ey) > 1e-5f) (ey > 0 ? clo : chi) = dy * k;
      else if (-dy * ex < 0) clo = 1e4f, chi = -1e4f;  // строка целиком не с той стороны
      if (frac <= 0.5f) ia = fmaxf(0, clo), ib = chi;  // правая половина ∩ сторона луча
      else {  // дуга — правая половина ∪ сторона луча; дорожка — левая половина без стороны луча
        inv = true;
        if (clo <= -1e4f) ia = chi, ib = 0;
        else ia = -1e4f, ib = fminf(clo, 0);
      }
    }
    const int xA0 = ceil_i(cx + ia - 0.5f), xA1 = halo_floor(cx + ib - 0.5f);  // пиксели внутри отрезка
    const float ho = halo_sqrt(ro5 - dy2), hin = dy2 < ri5 ? halo_sqrt(ri5 - dy2) : -1;
    const float hf_out = dy2 < ro_in ? halo_sqrt(ro_in - dy2) : -1, hf_in = dy2 < ri_in ? halo_sqrt(ri_in - dy2) : 0;
    // Две части строки кольца (между ними — дырка) и в каждой — где кольцо закрывает пиксель целиком. Строка, где
    // дырка уже не накрывает центров пикселей (hin < 0), делится посередине: внутренний круг ещё может задевать её
    // пиксели (hf_in > 0) — они не целиком в кольце, их доля — по пикселю. Раньше такую строку заливали целиком: у
    // кольца сверху и снизу была лишняя строка по внутреннему краю шириной ~40 px — оно казалось приплюснутым
    const int xm = halo_floor(cx);
    const int seg[2][4] = {
        {ceil_i(cx - ho - 0.5f), hin > 0 ? halo_floor(cx - hin - 0.5f) : xm - 1,
         hf_out >= 0 ? ceil_i(cx - hf_out - 0.5f) : 1, hf_out >= 0 ? halo_floor(cx - hf_in - 0.5f) : 0},
        {hin > 0 ? ceil_i(cx + hin - 0.5f) : xm, halo_floor(cx + ho - 0.5f),
         hf_out >= 0 ? ceil_i(cx + hf_in - 0.5f) : 1, hf_out >= 0 ? halo_floor(cx + hf_out - 0.5f) : 0}};
    for (auto &sg : seg) {
      const int xa = max(hb.x0, sg[0]), xb = min(hb.x1, sg[1]);
      int fa = max(sg[2], xa), fb = min(sg[3], xb);  // целиком закрытая часть
      for (int x = xa; x <= xb; x++) {
        const bool in_iv = x >= xA0 && x <= xA1, arc = inv ? !in_iv : in_iv;
        if (x >= fa && x <= fb) {  // середина: отрезок до границы дуги или до края
          const int end = min(fb, x < xA0 ? xA0 - 1 : x <= xA1 ? xA1 : fb);
          ring_run(row, y, x, end, arc, P, T, has_track);
          x = end;
          continue;
        }
        const float dx = x + 0.5f - cx, d2 = dx * dx + dy2;
        const float c_in = inv_i ? (d2 - ri2) * inv_i + 0.5f : 1, c_out = (ro2 - d2) * inv_o + 0.5f;
        const float cov = halo_clamp01(fminf(c_in, c_out));
        if (cov <= 0) continue;
        if (arc) put(row + x, P, (int)(cov * P.A));
        else if (has_track) put(row + x, T, (int)(cov * T.A));
      }
    }
  }
  if (!none && !all) {  // круглые концы дуги
    halo_circle(cx, cy - r, hw, rgb, alpha);
    halo_circle(cx + r * ex, cy + r * ey, hw, rgb, alpha);
  }
}

// ---------- Дуга между двумя углами ----------
// Синус и косинус концов — с запоминанием (дугу рисуют в каждой пачке на каждом ядре с теми же углами)
static void sincos_cached(float a, float *s, float *c) {
  static float key[2][8], vs[2][8], vc[2][8];
  static uint8_t next[2];
  const int core = xPortGetCoreID();
  for (int i = 0; i < 8; i++)
    if (key[core][i] == a && (vs[core][i] != 0 || vc[core][i] != 0)) {
      *s = vs[core][i], *c = vc[core][i];
      return;
    }
  *s = sinf(a), *c = cosf(a);
  const int i = next[core]++ & 7;
  key[core][i] = a, vs[core][i] = *s, vc[core][i] = *c;
}

// Покрытие пикселя — по расстоянию до средней линии дуги: внутри сектора — до окружности (без корня: рядом с ней
// d − r ≈ (d² − r²)/2r), вне сектора — до ближнего конца (круглые концы). Перебираем только рамку дуги и только
// кольцо по радиусу: дуги у нас короткие (индикатор, «червяк»), середина заливкой не нужна
void HALO_HOT halo_arc(float cx, float cy, float r, float hw, float a0, float a1, uint32_t rgb, float alpha) {
  if (a1 <= a0 || hw <= 0 || r <= 0 || alpha <= 0) return;
  const float ro = r + hw + 1;
  if (!halo_hits(cx - ro, cy - ro, cx + ro, cy + ro)) return;
  float s0, c0, s1, c1;
  sincos_cached(a0, &s0, &c0);
  sincos_cached(a1, &s1, &c1);
  const float d0x = s0, d0y = -c0, d1x = s1, d1y = -c1;  // направления на начало и конец
  float bx0 = fminf(d0x, d1x), bx1 = fmaxf(d0x, d1x), by0 = fminf(d0y, d1y), by1 = fmaxf(d0y, d1y);
  for (int k = 0; k < 4; k++) {  // 12, 3, 6, 9 часов внутри дуги
    float ak = k * (HALO_PI / 2);
    while (ak - 2 * HALO_PI >= a0) ak -= 2 * HALO_PI;  // (an arc that starts before −90°: its left side was cut off)
    while (ak < a0) ak += 2 * HALO_PI;
    if (ak > a1) continue;
    if (k == 0) by0 = -1;
    if (k == 1) bx1 = 1;
    if (k == 2) by1 = 1;
    if (k == 3) bx0 = -1;
  }
  const float e = hw + 1;
  const int ya = max(hb.y, halo_floor(cy + by0 * r - e)), yb = min(hb.y + hb.rows - 1, ceil_i(cy + by1 * r + e));
  const int xa = max(hb.x0, halo_floor(cx + bx0 * r - e)), xb = min(hb.x1, ceil_i(cx + bx1 * r + e));
  if (xa > xb || ya > yb) return;
  const Paint P = paint(rgb, alpha);
  const bool big = a1 - a0 > HALO_PI;
  const float e0x = cx + r * d0x, e0y = cy + r * d0y, e1x = cx + r * d1x, e1y = cy + r * d1y;
  const float lo = fmaxf(0, r - hw - 0.5f), lo2 = lo * lo, hi2 = (r + hw + 0.5f) * (r + hw + 0.5f);
  const float r2 = r * r, inv2r = 0.5f / r, cap2 = (hw + 0.5f) * (hw + 0.5f);
  // A thick arc (a slider along the glass: 52 px) — its distance taken exactly: the one without the root is off by hw²/2r
  // (1.7 px there), and its inner edge came out hard, cut where the ring starts (2 Dec 2026)
  const bool thick = hw > 10;  // (the rings and progress arcs elsewhere — 12 px at most — stay as they were)
  for (int y = ya; y <= yb; y++) {
    const float dy = y + 0.5f - cy, dy2 = dy * dy;
    if (dy2 > hi2) continue;
    uint16_t *row = halo_row(y);
    // Кольцо на этой строке — два отрезка (или один над и под дыркой): перебираем только их, а не всю рамку дуги
    const float ho = halo_sqrt(hi2 - dy2), hi_ = dy2 < lo2 ? halo_sqrt(lo2 - dy2) : -1;
    const int seg[2][2] = {{max(xa, halo_floor(cx - ho - 0.5f)), min(xb, hi_ < 0 ? ceil_i(cx + ho) : ceil_i(cx - hi_))},
                           {hi_ < 0 ? 1 : max(xa, halo_floor(cx + hi_ - 0.5f)), hi_ < 0 ? 0 : min(xb, ceil_i(cx + ho))}};
    for (const auto &sg : seg)
    for (int x = sg[0]; x <= sg[1]; x++) {
      const float dx = x + 0.5f - cx, d2 = dx * dx + dy2;
      if (d2 < lo2 || d2 > hi2) continue;  // круглые концы тоже лежат в кольце по радиусу
      const float cs = d0x * dy - d0y * dx, ce = dx * d1y - dy * d1x;  // ≥ 0 — по часовой от начала / до конца
      float cov;
      if (big ? (cs >= 0 || ce >= 0) : (cs >= 0 && ce >= 0)) {
        cov = hw + 0.5f - (thick ? fabsf(halo_sqrt(d2) - r) : fabsf(d2 - r2) * inv2r);
      } else {
        const float ux0 = x + 0.5f - e0x, uy0 = y + 0.5f - e0y, ux1 = x + 0.5f - e1x, uy1 = y + 0.5f - e1y;
        const float q = fminf(ux0 * ux0 + uy0 * uy0, ux1 * ux1 + uy1 * uy1);
        if (q >= cap2) continue;
        cov = hw + 0.5f - halo_sqrt(q);
      }
      if (cov > 0) put(row + x, P, (int)(fminf(cov, 1) * P.A));
    }
  }
}

// ---------- Затемнить слой внутри круга ----------
// Пиксель 565 растянут в 32 бита (G — сверху, R и B — снизу, между ними зазоры): три канала — одним умножением,
// яркость — 32 ступени, вместо урезания — порог узора 4×4 (средний цвет точный). Край круга — с долей покрытия:
// за ним может быть соседний слой
static inline uint16_t fade_px(uint16_t c, uint32_t k5, uint32_t bias) {
  uint32_t d = HALO_PX(c);
  d = (d | d << 16) & 0x07E0F81F;
  d = ((d * k5 + bias) >> 5) & 0x07E0F81F;
  return HALO_PX((uint16_t)(d | d >> 16));
}

void HALO_HOT halo_fade_circle(float cx, float cy, float r, float k) {
  const uint32_t k5 = (uint32_t)(halo_clamp01(k) * 32 + 0.5f);
  if (k5 >= 32 || r <= 0 || !halo_hits(cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1)) return;
  const float ro2 = (r + 0.5f) * (r + 0.5f), ri = r - 0.5f, r2 = r * r, inv2r = 0.5f / r;
  const int ya = max(hb.y, halo_floor(cy - r - 1)), yb = min(hb.y + hb.rows - 1, ceil_i(cy + r + 1));
  for (int y = ya; y <= yb; y++) {
    const float dy = y + 0.5f - cy, dy2 = dy * dy;
    if (dy2 >= ro2) continue;
    uint16_t *row = halo_row(y);
    const uint8_t *t = BAYER[y & 3];
    uint32_t bias[4];
    for (int i = 0; i < 4; i++) bias[i] = (t[i] * 2 + 1) * 0x00200801u;
    const float ho = halo_sqrt(ro2 - dy2);
    const int xa = max(hb.x0, ceil_i(cx - ho - 0.5f)), xb = min(hb.x1, halo_floor(cx + ho - 0.5f));
    int xi0 = xb + 1, xi1 = xb;  // целиком внутри
    if (ri > 0 && dy2 < ri * ri) {
      const float hi = halo_sqrt(ri * ri - dy2);
      xi0 = max(xa, ceil_i(cx - hi - 0.5f)), xi1 = min(xb, halo_floor(cx + hi - 0.5f));
    }
    for (int x = xa; x <= xb; x++) {
      if (x == xi0 && xi0 <= xi1) {
        for (; x <= xi1; x++)
          if (row[x]) row[x] = fade_px(row[x], k5, bias[x & 3]);
        x = xi1;
        continue;
      }
      if (!row[x]) continue;
      const float dx = x + 0.5f - cx, cov = halo_clamp01((r2 - dx * dx - dy2) * inv2r + 0.5f);
      const uint32_t kp = 32 - (uint32_t)((32 - k5) * cov + 0.5f);  // край: затемнить на долю покрытия
      if (kp < 32) row[x] = fade_px(row[x], kp, bias[x & 3]);
    }
  }
}

// ---------- Всё вне круга — чёрным ----------
void HALO_HOT halo_clip_circle(float cx, float cy, float r) {
  const float ro2 = (r + 0.5f) * (r + 0.5f), ri = r - 0.5f, r2 = r * r, inv2r = 0.5f / fmaxf(r, 0.5f);
  for (int y = hb.y; y < hb.y + hb.rows; y++) {
    uint16_t *row = halo_row(y);
    const float dy = y + 0.5f - cy, dy2 = dy * dy;
    if (dy2 >= ro2) {
      halo_span(row, hb.x0, hb.x1, 0);
      continue;
    }
    const float ho = halo_sqrt(ro2 - dy2);
    const int xa = max(hb.x0, ceil_i(cx - ho - 0.5f)), xb = min(hb.x1, halo_floor(cx + ho - 0.5f));
    if (xa > hb.x0) halo_span(row, hb.x0, min(xa - 1, hb.x1), 0);
    if (xb < hb.x1) halo_span(row, max(xb + 1, hb.x0), hb.x1, 0);
    int xi0 = xb + 1, xi1 = xb;  // внутри — не трогаем
    if (ri > 0 && dy2 < ri * ri) {
      const float hi = halo_sqrt(ri * ri - dy2);
      xi0 = max(xa, ceil_i(cx - hi - 0.5f)), xi1 = min(xb, halo_floor(cx + hi - 0.5f));
    }
    for (int x = xa; x <= xb; x++) {
      if (x == xi0 && xi0 <= xi1) {
        x = xi1;
        continue;
      }
      const float dx = x + 0.5f - cx, cov = halo_clamp01((r2 - dx * dx - dy2) * inv2r + 0.5f);
      if (cov < 1) halo_blend(row + x, 0, 0, 0, (int)((1 - cov) * 256));
    }
  }
}

// ---------- Маски: буквы и одноцветные значки ----------
static inline int nib(const uint8_t *row, int i) {
  const uint8_t b = row[i >> 1];
  return (i & 1) ? (b & 15) : (b >> 4);
}

// Пиксель маски с покрытием v (1..15): на сплошном фоне — готовый цвет, иначе смешивание
static inline void pix(uint16_t *p, const Paint &P, int v) {
  if (P.lut) *p = P.lut[v];
  else put(p, P, v == 15 ? P.A : (v * 17 * P.A) >> 8);
}
// Цвет строки (halo_mask_rows): на чёрном пикселе — готовый цвет (то же, что дало бы смешивание с чёрным), на другом —
// смешивание, как у pix
static inline void pix(uint16_t *p, const HaloPaint &P, int v) {
  if (!*p) {
    *p = P.blk[v];
    return;
  }
  const int a = v == 15 ? P.A : (v * 17 * P.A) >> 8;
  if (a >= 256) *p = P.c;
  else if (a > 0) halo_blend(p, P.r5, P.g6, P.b5, a);
}

void halo_paint(HaloPaint &P, uint32_t rgb, float alpha) {
  const Paint Q = paint(rgb, alpha);
  P.c = Q.c, P.r5 = Q.r5, P.g6 = Q.g6, P.b5 = Q.b5, P.A = Q.A;
  P.blk[0] = 0;
  for (int v = 1; v < 16; v++) {  // ровно как put поверх чёрного: halo_blend от 0
    const int a = v == 15 ? P.A : (v * 17 * P.A) >> 8;
    P.blk[v] = a >= 256 ? P.c : a > 0 ? HALO_PX(((P.r5 * a + 128) >> 8) << 11 | ((P.g6 * a + 128) >> 8) << 5 | ((P.b5 * a + 128) >> 8)) : 0;
  }
}

// Цвет маски: один на весь вызов (OnePaint) или свой у каждой строки экрана (RowPaints: градиент; nullptr — строку не
// рисовать). Пути масок — шаблоны по нему: один и тот же код, у одного цвета — как был
struct OnePaint {
  const Paint &P;
  static constexpr const uint8_t *full = nullptr;
  inline const Paint *operator()(int) const { return &P; }
};
struct RowPaints {
  const HaloPaint *rows;
  int y0, n;
  const uint8_t *full;  // the mask's solid runs (halo_mask_full) or nullptr
  inline const HaloPaint *operator()(int y) const {
    const int i = y - y0;
    return i >= 0 && i < n && rows[i].A > 0 ? &rows[i] : nullptr;
  }
};
#define HALO_INLINE inline __attribute__((always_inline))
#define HALO_FULL_RUNS 4

// Пиксели lo..hi со значением маски 15: цвет строки — ровно то, что дал бы pix(…, 15) каждому
static inline bool full_fill(uint16_t *row, int lo, int hi, const Paint &) {
  return false;  // (one color a call: as before)
}
static inline bool full_fill(uint16_t *row, int lo, int hi, const HaloPaint &P) {
  if (P.A >= 256) {
    halo_span(row, lo, hi, P.c);  // (black or not: 15 at full alpha is the color itself)
    return true;
  }
  for (int x = lo; x <= hi; x++) pix(row + x, P, 15);
  return true;
}

void halo_mask_full(const HaloMask &m, uint8_t *out) {
  const int stride = (m.w + 1) / 2;
  for (int r = 0; r < m.h; r++) {
    uint8_t *o = out + r * 2 * HALO_FULL_RUNS;
    for (int k = 0; k < HALO_FULL_RUNS; k++) o[2 * k] = 1, o[2 * k + 1] = 0;  // none
    if (m.w > 255) continue;
    const uint8_t *bits = m.bits + r * stride;
    int n = 0;
    for (int i = 0; i < m.w && n < HALO_FULL_RUNS;) {
      if (nib(bits, i) != 15) {
        i++;
        continue;
      }
      int e = i;
      while (e + 1 < m.w && nib(bits, e + 1) == 15) e++;
      if (e - i >= 5) o[2 * n] = i, o[2 * n + 1] = e, n++;
      i = e + 1;
    }
  }
}

// Готовые цвета краёв поверх сплошного фона bg: у маски всего 16 уровней — 16 цветов на вызов вместо смешивания
// каждого пикселя (~40 тактов: распаковать, три умножения, упаковать)
static void make_lut(uint16_t lut[16], const Paint &P, uint32_t bg) {
  // фон — ближайшим уровнем: под буквами он узором, и края букв не должны отличаться от него оттенком
  const int br = (lv5(bg >> 16 & 255) + 8) >> 4, bgr = (lv6(bg >> 8 & 255) + 8) >> 4, bb = (lv5(bg & 255) + 8) >> 4;
  for (int v = 0; v < 16; v++) {
    const int a = (v * 17 * P.A) >> 8;  // 0..256
    const int r = br + (((P.r5 - br) * a + 128) >> 8), g = bgr + (((P.g6 - bgr) * a + 128) >> 8);
    const int b = bb + (((P.b5 - bb) * a + 128) >> 8);
    lut[v] = HALO_PX((r << 11) | (g << 5) | b);
  }
}

// Нулевая строка маски — вместо строк за краем маски (ширина маски — до 512 пикселей)
static const uint8_t ZERO[257] = {0};

// Последний непустой столбец строки по ext: в байте — до 254, 255 — «до конца строки» (маска шире 256: строка по
// дуге, halo_text_arc)
static inline int ext_end(const uint8_t *ext, int r, int w) {
  return ext[2 * r + 1] == 255 ? w - 1 : ext[2 * r + 1];
}
// Отрезок строки маски, где что-то есть (ext); e0 > e1 — пусто
static inline void ext_of(const HaloMask &m, int r, int &e0, int &e1) {
  if (r >= 0 && r < m.h && m.ext[2 * r] <= m.ext[2 * r + 1]) e0 = min(e0, (int)m.ext[2 * r]), e1 = max(e1, ext_end(m.ext, r, m.w));
}

template <class PF> static HALO_INLINE void mask_1x_t(const HaloMask &m, int X, int Y, const PF &pf) {
  const int stride = (m.w + 1) / 2;
  const int ya = max(Y, hb.y), yb = min(Y + m.h - 1, hb.y + hb.rows - 1);
  for (int y = ya; y <= yb; y++) {
    const auto *Pp = pf(y);
    if (!Pp) continue;
    const auto &P = *Pp;
    const int r = y - Y, e0 = m.ext[2 * r], e1 = ext_end(m.ext, r, m.w);
    if (e0 > e1) continue;
    const int xa = max(X + e0, hb.x0), xb = min(X + e1, hb.x1);
    const uint8_t *bits = m.bits + r * stride;
    uint16_t *row = halo_row(y);
    for (int x = xa; x <= xb; x++) {
      const int v = nib(bits, x - X);
      if (v) pix(row + x, P, v);
    }
  }
}
static void HALO_HOT mask_1x(const HaloMask &m, int X, int Y, const Paint &P) {
#if defined(CONFIG_IDF_TARGET_ESP32P4) && !defined(__EMSCRIPTEN__)
  // P4: непрозрачные буквы — по два пикселя из байта: пустые мимо, сплошные парой, смешиваются только края. Точки те же
  if (P.A >= 256 && !P.lut) {
    const int stride = (m.w + 1) / 2;
    for (int y = max(Y, hb.y), ye = min(Y + m.h - 1, hb.y + hb.rows - 1); y <= ye; y++) {
      const int r = y - Y, e0 = m.ext[2 * r], e1 = ext_end(m.ext, r, m.w);
      if (e0 > e1) continue;
      int i = max(e0, hb.x0 - X);
      const int ie = min(e1, hb.x1 - X);
      const uint8_t *bits = m.bits + r * stride;
      uint16_t *o = halo_row(y) + X;
      const auto one = [&](int k, int v) {
        if (v) pix(o + k, P, v);
      };
      if (i <= ie && (i & 1)) one(i, bits[i >> 1] & 15), i++;
      for (; i < ie; i += 2) {
        const int b = bits[i >> 1];
        if (!b) continue;
        if (b == 255) o[i] = o[i + 1] = P.c;
        else one(i, b >> 4), one(i + 1, b & 15);
      }
      if (i == ie) one(i, bits[i >> 1] >> 4);
    }
    return;
  }
#endif
  mask_1x_t(m, X, Y, OnePaint{P});
}
// (a call, not a second copy inlined: internal memory is tight)
static inline void mask_1x_of(const HaloMask &m, int X, int Y, const OnePaint &pf) {
  mask_1x(m, X, Y, pf.P);
}
static inline void mask_1x_of(const HaloMask &m, int X, int Y, const RowPaints &pf) {
  mask_1x_t(m, X, Y, pf);
}

// Масштаб 1, но верх — с долей пикселя (лента едет вверх-вниз, буквы не дрожат относительно плашек): строка экрана —
// смесь двух соседних строк маски, только там, где в них что-то есть (2 чтения на пиксель вместо 4 у масштаба)
template <class PF> static HALO_INLINE void mask_suby_t(const HaloMask &m, int X, float fy, const PF &pf) {
  const int stride = (m.w + 1) / 2, Y = halo_floor(fy), t = (int)((fy - Y) * 256 + 0.5f);  // t — вес строки выше
  if (t <= 0 || t >= 256) return mask_1x_of(m, X, Y + (t >= 256), pf);
  const int ya = max(Y, hb.y), yb = min(Y + m.h, hb.y + hb.rows - 1);
  for (int y = ya; y <= yb; y++) {
    const auto *Pp = pf(y);
    if (!Pp) continue;
    const auto &P = *Pp;
    const int r = y - Y;
    int e0 = 1 << 14, e1 = -1;
    ext_of(m, r, e0, e1), ext_of(m, r - 1, e0, e1);
    if (e0 > e1) continue;
    // Строки маски выше и ниже края — нулевые (ZERO): без проверок на каждом пикселе
    const uint8_t *b0 = r < m.h ? m.bits + r * stride : ZERO, *b1 = r >= 1 ? m.bits + (r - 1) * stride : ZERO;
    const int xa = max(X + e0, hb.x0), xb = min(X + e1, hb.x1), t0 = 256 - t;
    uint16_t *row = halo_row(y);
    for (int x = xa; x <= xb; x++) {
      const int i = x - X, v = (nib(b0, i) * t0 + nib(b1, i) * t + 128) >> 8;
      if (v) pix(row + x, P, v);
    }
  }
}
static void HALO_HOT mask_suby(const HaloMask &m, int X, float fy, const Paint &P) {
  mask_suby_t(m, X, fy, OnePaint{P});
}

// Масштаб: для пикселя экрана — точка маски (16.16) и среднее четырёх соседей (билинейно: без дрожи). По строке —
// только столбцы, где в двух строках маски что-то есть (ext)
template <class PF> static HALO_INLINE void mask_scaled_t(const HaloMask &m, float fx, float fy, float s, const PF &pf) {
  const int stride = (m.w + 1) / 2;
  const float inv = 1 / s;
  const int xa = max(hb.x0, halo_floor(fx)), xb = min(hb.x1, ceil_i(fx + m.w * s));
  const int ya = max(hb.y, halo_floor(fy)), yb = min(hb.y + hb.rows - 1, ceil_i(fy + m.h * s));
  const int32_t du = (int32_t)(inv * 65536);
  for (int y = ya; y <= yb; y++) {
    const auto *Pp = pf(y);
    if (!Pp) continue;
    const auto &P = *Pp;
    const int32_t v = (int32_t)(((y + 0.5f - fy) * inv - 0.5f) * 65536);
    const int j = v >> 16, fj = (v >> 8) & 255;
    if (j < -1 || j >= m.h) continue;
    int e0 = 1 << 14, e1 = -1;
    ext_of(m, j, e0, e1), ext_of(m, j + 1, e0, e1);
    if (e0 > e1) continue;
    const int xs = max(xa, halo_floor(fx + (e0 - 1) * s)), xe = min(xb, ceil_i(fx + (e1 + 2) * s));
    const uint8_t *r0 = j >= 0 ? m.bits + j * stride : ZERO, *r1 = j + 1 < m.h ? m.bits + (j + 1) * stride : ZERO;
    uint16_t *row = halo_row(y);
    const int32_t us = (int32_t)(((xs + 0.5f - fx) * inv - 0.5f) * 65536);  // u at xs; at x — us + (x − xs)·du
    // Пиксели x0..x1 по одному (u — тот же, что шагом от xs: целые)
    auto each = [&](int x0, int x1) {
    int32_t u = us + (x0 - xs) * du;
    for (int x = x0; x <= x1; x++, u += du) {
      const int i = u >> 16, fi = (u >> 8) & 255;
      int a00, a01, a10, a11;
      if (i >= 0 && i < m.w - 1) {  // внутри маски: две соседние точки — из одного байта или двух соседних
        const uint8_t *p0 = r0 + (i >> 1), *p1 = r1 + (i >> 1);
        if (i & 1) a00 = p0[0] & 15, a01 = p0[1] >> 4, a10 = p1[0] & 15, a11 = p1[1] >> 4;
        else a00 = p0[0] >> 4, a01 = p0[0] & 15, a10 = p1[0] >> 4, a11 = p1[0] & 15;
      } else {  // у левого и правого края маски
        if (i < -1 || i >= m.w) continue;
        const bool i0 = i >= 0, i1 = i + 1 < m.w;
        a00 = i0 ? nib(r0, i) : 0, a01 = i1 ? nib(r0, i + 1) : 0, a10 = i0 ? nib(r1, i) : 0, a11 = i1 ? nib(r1, i + 1) : 0;
      }
      if (!(a00 | a01 | a10 | a11)) continue;
      if ((a00 & a01 & a10 & a11) == 15) {  // inside the letter: 15 whatever the weights (the same as the sum below)
        pix(row + x, P, 15);
        continue;
      }
      const int top = (a00 << 8) + (a01 - a00) * fi, bot = (a10 << 8) + (a11 - a10) * fi;
      const int a = ((top << 8) + (bot - top) * fj) >> 16;  // 0..15
      if (a) pix(row + x, P, a);
    }
    };
    // Сплошная середина буквы (обе строки маски — 15 на отрезке столбцов [c0, c1]): там у пикселя все четыре точки —
    // 15, его значение 15 при любых весах — отрезком, без выборки по точкам. Остальное — по одному, как было
    int x = xs;
    if (pf.full && j >= 0 && j + 1 < m.h) {
      const uint8_t *fa = pf.full + j * (2 * HALO_FULL_RUNS), *fb = fa + 2 * HALO_FULL_RUNS;
      for (int ka = 0, kb = 0; ka < HALO_FULL_RUNS && kb < HALO_FULL_RUNS && x <= xe;) {
        const int a0 = fa[2 * ka], a1 = fa[2 * ka + 1], b0 = fb[2 * kb], b1 = fb[2 * kb + 1];
        if (a0 > a1 || b0 > b1) break;  // (runs are packed from the first)
        const int c0 = max(a0, b0), c1 = min(a1, b1);
        if (a1 < b1) ka++;
        else kb++;
        if (c1 - c0 < 2) continue;
        // pixels with c0 ≤ u >> 16 ≤ c1 − 1 (u = us + (x − xs)·du, du > 0)
        const int32_t n0 = (c0 << 16) - us, n1 = (c1 << 16) - 1 - us;
        if (n1 < 0) continue;
        int lo = n0 <= 0 ? xs : xs + (n0 + du - 1) / du, hi = xs + n1 / du;
        if (lo < x) lo = x;
        if (hi > xe) hi = xe;
        if (lo > hi) continue;
        each(x, lo - 1);
        if (full_fill(row, lo, hi, P)) x = hi + 1;
        else x = lo;  // (cannot fill this paint at once: by one, as before)
      }
    }
    each(x, xe);
  }
}
static void HALO_HOT mask_scaled(const HaloMask &m, float fx, float fy, float s, const Paint &P) {
  mask_scaled_t(m, fx, fy, s, OnePaint{P});
}

bool halo_subpixel;

void HALO_HOT halo_mask(const HaloMask &m, float x, float y, uint32_t rgb, float alpha, float scale, int32_t bg) {
  if (alpha <= 0 || !halo_hits(x - 1, y - 1, x + m.w * scale + 1, y + m.h * scale + 1)) return;
  Paint P = paint(rgb, alpha);
  uint16_t lut[16];
  if (bg >= 0) make_lut(lut, P, bg), P.lut = lut;
  if (fabsf(scale - 1) >= 0.002f) mask_scaled(m, x, y, scale, P);
#ifndef HALO_TALL_BANDS
  else if (halo_subpixel) mask_suby(m, halo_floor(x + 0.5f), y, P);
#endif
  else mask_1x(m, halo_floor(x + 0.5f), halo_floor(y + 0.5f), P);
}

// Те же пути, что у halo_mask, но цвет — у каждой строки свой: одним вызовом на пачку вместо вызова на строку. Во флеше:
// внутренняя память тесна, а цикл маленький — живёт в кэше
void halo_mask_rows(const HaloMask &m, float x, float y, float scale, const HaloPaint *rows, int y0, int n,
                    const uint8_t *full) {
  if (!halo_hits(x - 1, y - 1, x + m.w * scale + 1, y + m.h * scale + 1)) return;
  const RowPaints pf{rows, y0, n, full};
  if (fabsf(scale - 1) >= 0.002f) mask_scaled_t(m, x, y, scale, pf);
  else if (halo_subpixel) mask_suby_t(m, halo_floor(x + 0.5f), y, pf);
  else mask_1x_t(m, halo_floor(x + 0.5f), halo_floor(y + 0.5f), pf);
}

// ---------- Текст ----------
// (a text cut in the middle of a letter ends there: the 0 at its end is never stepped over)
static uint32_t utf8_next(const char *&s) {
  const uint8_t c = *s++;
  if (c < 0x80) return c;
  int more = (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : 3;
  uint32_t v = c & (0x3F >> more);
  for (; more && (*s & 0xC0) == 0x80; more--) v = v << 6 | (*s++ & 63);
  return more ? 0xFFFD : v;
}

static const HaloMask *glyph(const HaloFont &f, uint32_t cp) {
  int lo = 0, hi = f.count - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    if (f.codes[mid] == cp) return &f.glyphs[mid];
    if (f.codes[mid] < cp) lo = mid + 1;
    else hi = mid - 1;
  }
#ifdef __EMSCRIPTEN__
  // (the editor's page: a letter the font has not got — the words' checks list them, lang.h: globalThis.haloMissing
  // "size:U+code")
  if ((cp > ' ' && cp < 0x7F) || (cp >= 0x400 && cp < 0x500))
    EM_ASM({ (globalThis.haloMissing ??= new Set()).add($0 + ':' + $1.toString(16)); }, f.size, cp);
#endif
  return nullptr;
}

const HaloMask *halo_glyph(const HaloFont &f, uint32_t code) {
  return glyph(f, code);
}

uint32_t halo_utf8_next(const char *&s) {
  return utf8_next(s);
}

int halo_text_width(const HaloFont &f, const char *s, int spacing) {
  int w = 0;
  while (*s) {
    const HaloMask *g = glyph(f, utf8_next(s));
    if (g) w += g->adv + spacing;
  }
  return w > 0 ? w - spacing : 0;
}

void HALO_HOT halo_text(const HaloFont &f, const char *s, float x, float y, uint32_t rgb, float alpha, int align,
                        float scale, int spacing, int32_t bg) {
  if (alpha <= 0 || y + f.line * scale + 2 < hb.y || y - 2 >= hb.y + hb.rows) return;
  // Буквы строки — один раз: и для ширины, и для рисования (раньше — два поиска каждой буквы в каждой пачке)
  const HaloMask *gs[64];
  int n = 0, width = 0;
  for (const char *p = s; *p && n < 64;) {
    const HaloMask *g = glyph(f, utf8_next(p));
    if (g) gs[n++] = g, width += g->adv + spacing;
  }
  const float tw = (n ? width - spacing : 0) * scale;
  if (align == 1) x -= tw / 2;
  else if (align == 2) x -= tw;
  if (!halo_hits(x - 2, y - 2, x + tw + 2, y + f.line * scale + 2)) return;
  Paint P = paint(rgb, alpha);
  uint16_t lut[16];
  if (bg >= 0) make_lut(lut, P, bg), P.lut = lut;
  const bool one = fabsf(scale - 1) < 0.002f, suby = one && halo_subpixel;
  const int X = halo_floor(x + 0.5f), Y = halo_floor(y + 0.5f);
  int pen = 0;
  for (int k = 0; k < n; k++) {
    const HaloMask *g = gs[k];
    if (suby) mask_suby(*g, X + pen + g->ox, y + g->oy, P);
    else if (one) mask_1x(*g, X + pen + g->ox, Y + g->oy, P);
    else {
      const float gx = x + (pen + g->ox) * scale, gy = y + g->oy * scale;
      if (halo_hits(gx - 1, gy - 1, gx + g->w * scale + 1, gy + g->h * scale + 1)) mask_scaled(*g, gx, gy, scale, P);
    }
    pen += g->adv + spacing;
  }
}

float halo_text_mid(const HaloFont &f, const char *s) {
  float t = 1e9f, b = -1e9f;
  while (*s) {
    const HaloMask *g = glyph(f, utf8_next(s));
    if (!g || (g->w <= 1 && g->h <= 1)) continue;  // пробел — пустая маска 1×1
    t = fminf(t, g->oy), b = fmaxf(b, g->oy + g->h);
  }
  return t <= b ? (t + b) / 2 : f.line / 2.0f;
}

// ---------- Строка по дуге — в маску (как make_text_arc в AmoledWear) ----------
bool halo_text_arc(HaloMask &m, const HaloFont &f, const char *s, float mid, float rad, float angle, bool bottom,
                   int spacing, float *ox, float *oy) {
  struct G {
    const HaloMask *g;
    float px, py, rot;
  };
  G gs[48];
  int n = 0;
  const float width = halo_text_width(f, s, spacing), C = HALO_W / 2.0f;
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  int pen = 0;
  for (const char *p = s; *p && n < 48;) {
    const HaloMask *g = glyph(f, utf8_next(p));
    if (!g) continue;
    // Центр буквы вдоль строки — от её середины; насколько центр буквы выше середины строки
    const float gx = pen + g->ox + g->w * 0.5f - width * 0.5f, up = mid - (g->oy + g->h * 0.5f);
    pen += g->adv + spacing;
    if (g->w <= 1 && g->h <= 1) continue;
    const float th = bottom ? angle - gx / rad : angle + gx / rad, R = bottom ? rad - up : rad + up;
    G &q = gs[n++];
    q = {g, C + R * sinf(th), C - R * cosf(th), bottom ? th + HALO_PI : th};
    const float e = sqrtf((float)(g->w * g->w + g->h * g->h)) / 2 + 1;
    x0 = fminf(x0, q.px - e), y0 = fminf(y0, q.py - e), x1 = fmaxf(x1, q.px + e), y1 = fmaxf(y1, q.py + e);
  }
  if (!n) return false;
  const int ix = halo_floor(x0), iy = halo_floor(y0), w = ceil_i(x1) - ix + 1, h = ceil_i(y1) - iy + 1;
  uint8_t *a8 = (uint8_t *)calloc(w * h, 1);
  const int stride = (w + 1) / 2;
  uint8_t *bits = (uint8_t *)calloc(stride * h, 1), *ext = (uint8_t *)malloc(2 * h);
  if (!a8 || !bits || !ext) {
    free(a8), free(bits), free(ext);
    return false;
  }
  for (int i = 0; i < n; i++) {  // каждая буква — с поворотом, билинейно; из двух букв берём большую прозрачность
    const HaloMask &g = *gs[i].g;
    const float cs = cosf(gs[i].rot), sn = sinf(gs[i].rot), e = sqrtf((float)(g.w * g.w + g.h * g.h)) / 2 + 1;
    const int gstride = (g.w + 1) / 2;
    auto at = [&](int u, int v) { return u < 0 || v < 0 || u >= g.w || v >= g.h ? 0 : nib(g.bits + v * gstride, u); };
    for (int yy = halo_floor(gs[i].py - e); yy <= ceil_i(gs[i].py + e); yy++)
      for (int xx = halo_floor(gs[i].px - e); xx <= ceil_i(gs[i].px + e); xx++) {
        const int mx = xx - ix, my = yy - iy;
        if (mx < 0 || my < 0 || mx >= w || my >= h) continue;
        const float dx = xx + 0.5f - gs[i].px, dy = yy + 0.5f - gs[i].py;
        const float u = dx * cs + dy * sn + g.w / 2.0f - 0.5f, v = -dx * sn + dy * cs + g.h / 2.0f - 0.5f;
        if (u <= -1 || v <= -1 || u >= g.w || v >= g.h) continue;
        const int iu = halo_floor(u), iv = halo_floor(v);
        const float fu = u - iu, fv = v - iv;
        const float a = (at(iu, iv) * (1 - fu) + at(iu + 1, iv) * fu) * (1 - fv) +
                        (at(iu, iv + 1) * (1 - fu) + at(iu + 1, iv + 1) * fu) * fv;  // 0..15
        const int v8 = (int)(a * 17 + 0.5f);
        uint8_t &d = a8[my * w + mx];
        if (v8 > d) d = v8 > 255 ? 255 : v8;
      }
  }
  for (int y = 0; y < h; y++) {  // в 4 бита; у строки — первый и последний непустой столбец
    int e0 = w, e1 = -1;
    for (int x = 0; x < w; x++) {
      const int v4 = (a8[y * w + x] * 15 + 127) / 255;
      if (!v4) continue;
      bits[y * stride + x / 2] |= (x & 1) ? v4 : v4 << 4;
      if (x < e0) e0 = x;
      e1 = x;
    }
    ext[2 * y] = e1 < 0 ? 1 : min(e0, 255), ext[2 * y + 1] = e1 < 0 ? 0 : min(e1, 255);  // (255 — до конца строки: ext_end)
  }
  free(a8);
  // Сначала новая, потом старую — так у новой точно другой адрес (элемент замечает смену маски по адресу)
  uint8_t *old_bits = (uint8_t *)m.bits, *old_ext = (uint8_t *)m.ext;
  m = {(int16_t)w, (int16_t)h, 0, 0, (int16_t)w, bits, ext};
  free(old_bits), free(old_ext);
  if (ox) *ox = ix;
  if (oy) *oy = iy;
  return true;
}

// ---------- Цветные значки (цвет уже × прозрачность) ----------
// Поверх: d = d · (1 − a·A) + s · A, по каналам 565
// Пиксель дисплея (старший байт первым) ↔ «разложенный» RGB565: B — биты 0..4, R — 11..15, G — 21..26; между
// полями — запас, чтобы умножать все три канала на вес до 32 одним умножением
static inline uint32_t spread565(uint16_t px) {
  const uint32_t c = HALO_PX(px);
  return (c | (c << 16)) & 0x07E0F81F;
}
static inline uint16_t pack565(uint32_t c) {
  return HALO_PX((uint16_t)(c | (c >> 16)));
}
// Как img_put, но цвет уже разложен, а прозрачность целиком — A5 0..32
static inline void img_put5(uint16_t *p, uint32_t s, int a, int A5) {
  if (a == 15 && A5 >= 32) {
    *p = pack565(s);
    return;
  }
  const int k = (a * 17 * A5 + 128) >> 8;  // насколько закрываем фон, 0..32
  *p = pack565(((spread565(*p) * (32 - k) + s * A5) >> 5) & 0x07E0F81F);  // цвет уже умножен на прозрачность
}

static inline void img_put(uint16_t *p, uint16_t src, int a, int A) {  // a — 0..15, A — 0..256
  if (a == 15 && A >= 256) {
    *p = src;
    return;
  }
  const int k = (a * 17 * A) >> 8;  // насколько закрываем фон, 0..256
  const uint32_t d = HALO_PX(*p), s = HALO_PX(src);
  const int R = ((d >> 11) * (256 - k) + (s >> 11) * A) >> 8;
  const int G = (((d >> 5) & 63) * (256 - k) + ((s >> 5) & 63) * A) >> 8;
  const int B = ((d & 31) * (256 - k) + (s & 31) * A) >> 8;
  *p = HALO_PX((min(R, 31) << 11) | (min(G, 63) << 5) | min(B, 31));
}

void HALO_HOT halo_image(const HaloImage &im, float x, float y, float alpha, float scale) {
  if (alpha <= 0 || !halo_hits(x - 1, y - 1, x + im.w * scale + 1, y + im.h * scale + 1)) return;
  const int A = (int)(halo_clamp01(alpha) * 256 + 0.5f), stride = (im.w + 1) / 2;
  if (fabsf(scale - 1) < 0.002f) {
    const int X = halo_floor(x + 0.5f), Y = halo_floor(y + 0.5f);
    const int ya = max(Y, hb.y), yb = min(Y + im.h - 1, hb.y + hb.rows - 1);
    for (int yy = ya; yy <= yb; yy++) {
      const int r = yy - Y, e0 = im.ext[2 * r], e1 = ext_end(im.ext, r, im.w);
      if (e0 > e1) continue;
      const int xa = max(X + e0, hb.x0), xb = min(X + e1, hb.x1);
      const uint8_t *al = im.alpha + r * stride;
      const uint16_t *px = im.px + r * im.w - X;
      uint16_t *row = halo_row(yy);
      for (int xx = xa; xx <= xb; xx++) {
        const int a = nib(al, xx - X);
        if (a) img_put(row + xx, px[xx], a, A);
      }
    }
    return;
  }
  // С масштабом: билинейно по цвету и прозрачности. Только непустая часть строк (ext двух соседних строк картинки),
  // веса по 1/32 и три канала одним умножением (цвет «разложен» по 32 битам маской 0x07E0F81F): было ~100 тактов на
  // пиксель всего прямоугольника, значки погоды в переходах занимали 3–4,5 мс кадра
  const float inv = 1 / scale;
  const int xa = max(hb.x0, halo_floor(x)), xb = min(hb.x1, ceil_i(x + im.w * scale));
  const int ya = max(hb.y, halo_floor(y)), yb = min(hb.y + hb.rows - 1, ceil_i(y + im.h * scale));
  const int32_t du = (int32_t)(inv * 65536);
  const int A5 = (A + 4) >> 3;  // 0..32
  for (int yy = ya; yy <= yb; yy++) {
    const int32_t v = (int32_t)(((yy + 0.5f - y) * inv - 0.5f) * 65536);
    const int j = v >> 16, fj = (v >> 11) & 31;
    if (j < -1 || j >= im.h) continue;
    int e0 = 1 << 14, e1 = -1;
    for (int r = j; r <= j + 1; r++)
      if (r >= 0 && r < im.h && im.ext[2 * r] <= im.ext[2 * r + 1])
        e0 = min(e0, (int)im.ext[2 * r]), e1 = max(e1, ext_end(im.ext, r, im.w));
    if (e0 > e1) continue;
    const int xs = max(xa, halo_floor(x + (e0 - 1) * scale)), xe = min(xb, ceil_i(x + (e1 + 2) * scale));
    const bool j0 = j >= 0, j1 = j + 1 < im.h;
    const uint8_t *a0 = j0 ? im.alpha + j * stride : ZERO, *a1 = j1 ? im.alpha + (j + 1) * stride : ZERO;
    const uint16_t *p0 = im.px + (j0 ? j : 0) * im.w, *p1 = im.px + (j1 ? j + 1 : 0) * im.w;
    uint16_t *row = halo_row(yy);
    int32_t u = (int32_t)(((xs + 0.5f - x) * inv - 0.5f) * 65536);
    for (int xx = xs; xx <= xe; xx++, u += du) {
      const int i = u >> 16, fi = (u >> 11) & 31;
      if (i < -1 || i >= im.w) continue;
      const bool i0 = i >= 0, i1 = i + 1 < im.w;
      const int a00 = i0 ? nib(a0, i) : 0, a01 = i1 ? nib(a0, i + 1) : 0;
      const int a10 = i0 ? nib(a1, i) : 0, a11 = i1 ? nib(a1, i + 1) : 0;
      if (!(a00 | a01 | a10 | a11)) continue;
      // Внутри заливки (значки погоды — ровные цвета): все четыре соседа непрозрачны и одного цвета — его и ставим
      if ((a00 & a01 & a10 & a11) == 15) {
        const uint16_t q = p0[i];
        if (q == p0[i + 1] && q == p1[i] && q == p1[i + 1]) {
          if (A5 >= 32) row[xx] = q;
          else img_put5(row + xx, spread565(q), 15, A5);
          continue;
        }
      }
      const int w11 = (fi * fj) >> 5, w01 = fi - w11, w10 = fj - w11, w00 = 32 - fi - fj + w11;  // сумма — 32
      const int a = (a00 * w00 + a01 * w01 + a10 * w10 + a11 * w11 + 16) >> 5;                  // 0..15
      if (!a) continue;
      uint32_t c = 0;  // цвет уже умножен на прозрачность: у пустых точек он 0, их можно не брать
      if (a00) c += spread565(p0[i]) * w00;
      if (a01) c += spread565(p0[i + 1]) * w01;
      if (a10) c += spread565(p1[i]) * w10;
      if (a11) c += spread565(p1[i + 1]) * w11;
      img_put5(row + xx, (c >> 5) & 0x07E0F81F, a, A5);
    }
  }
}

// ---------- Пиксель-арт ----------
// Пиксель экрана → клетка картинки (поворот назад, деление на размер клетки), цвет клетки — как есть: края клеток
// резкие, как в GIF. По строке — только отрезок, где картинка есть (из неравенств 0 ≤ u < w, 0 ≤ v < h); u, v идут
// по пикселю сложением, в 16.16 (~20 тактов на пиксель). Без поворота — строка клеток отрезками одного цвета: заливкой
// по два пикселя за запись (на плате: кадр кота во весь экран — 16 мс на двух ядрах по пикселю, заливкой — в разы
// меньше). Во флеше, а не в IRAM: нужен не каждой прошивке, а внутренняя память тесная
static inline void pixels_span(float f0, float df, float inv_df, float lo_v, float hi_v, float &lo, float &hi) {
  if (fabsf(df) < 1e-7f) {
    if (f0 < lo_v || f0 >= hi_v) lo = 1, hi = 0;
    return;
  }
  float t0 = (lo_v - f0) * inv_df, t1 = (hi_v - f0) * inv_df;
  if (t0 > t1) {
    const float t = t0;
    t0 = t1, t1 = t;
  }
  lo = fmaxf(lo, t0), hi = fminf(hi, t1);
}

// Клетка (u, v) так, как она нарисована: своя; левее картинки (u < 0, до −trail, в её строках) — хвост: её столбцы
// [0, tp) снова и снова (только цвета сюжета); с tile — искорки по всей плоскости: картинка повторяется во все стороны
// (каждый ряд копий сдвинут вбок на halo_pixels_stagger — сетки не видно, а по строке искорки летят без шва), в копиях —
// только её искорки, а на месте сюжета (в самой картинке они за ним) — искорки с полвысоты ниже
struct PxLook {
  const HaloPixels &p;
  const uint8_t *cells;
  int rb, trail;
  bool tile;
  static int pmod(int a, int m) {
    const int r = a % m;
    return r < 0 ? r + m : r;
  }
  int at(int u, int v) const {
    const uint8_t b = cells[v * rb + (u >> 1)];
    return u & 1 ? b & 15 : b >> 4;
  }
  bool body(int k) const { return k && !(p.apart >> k & 1); }
  int operator()(int u, int v) const {
    if ((unsigned)v < (unsigned)p.h) {
      if ((unsigned)u < (unsigned)p.w) {
        const int k = at(u, v);
        if (!tile || body(k)) return k;
      } else if (u < 0 && u >= -trail && p.tp > 0) {
        const int k = at(pmod(u, p.tp), v);
        if (body(k)) return k;
      }
    }
    if (!tile) return 0;
    int vv = pmod(v, p.h);
    const int uu = pmod(u + (v - vv) / p.h * halo_pixels_stagger(p), p.w);
    if ((u != uu || v != vv) && uu >= p.bx0 && uu < p.bx1 && vv >= p.by0 && vv < p.by1) vv = pmod(vv + p.h / 2, p.h);
    const int k = at(uu, vv);
    return p.apart >> k & 1 ? k : 0;
  }
};

// Строка yy в клетках у левого края экрана (x = 0), 16.16; пиксель xx — ещё xx·DU, xx·DV. Отсюда и перебор, и
// искорки: пиксель попадает в одну и ту же клетку, кто бы его ни рисовал
static inline void px_row(float x, float y, float c, float n, float inv, float ax, float ay, int yy, int32_t &U0,
                          int32_t &V0) {
  const float fy = yy + 0.5f - y, ux = (0.5f - x) * c + fy * n, vx = fy * c - (0.5f - x) * n;
  U0 = halo_floor((ux * inv + ax) * 65536), V0 = halo_floor((vx * inv + ay) * 65536);
}

// Следующий пиксель, где клетка по одной оси сменится (U растёт на D за пиксель): точно, в целых и без деления на
// каждую клетку — как линия Брезенхема: после первой границы следующая через q или q + 1 пикселей (клетка больше
// пикселя: |D| ≤ 65536)
struct PxStep {
  int32_t next = INT32_MAX, q = 0, R = 0, D = 1, r = 0;
  void init(int32_t U, int32_t DU, int xx) {
    if (!DU) return;
    D = DU < 0 ? -DU : DU;
    const int32_t i = U >> 16, e = DU > 0 ? (i + 1) * 65536 - U : U - i * 65536 + 1, k = (e + D - 1) / D;
    r = k * D - e, q = 65536 / D, R = 65536 - q * D, next = xx + k;
  }
  void step() {
    if (next == INT32_MAX) return;
    const int32_t k = q + (r < R ? 1 : 0);
    r = k * D - 65536 + r, next += k;
  }
};


// Сюжет повёрнутой картинки (DU > 0) — строки пачки: горячий цикл — маленькой функцией во внутренней памяти (весь
// pixels_sparse — почти 9 КБ во флеше: кэш команд, 16 КБ, его не держит между пачками; так — на ~10 % быстрее)
struct PxRot {
  const uint8_t *cells;
  int rb, w, tp, trail, ulo, uhi, by0, by1;
  uint16_t apart, hide;
  const uint16_t *col;
  const int *r5, *g6, *b5;
  int A;
  bool blend;
  float x, y, c, n, inv, ax, ay, du, dv, inv_du, inv_dv;
  int32_t DU, DV;
};
static void HALO_HOT px_rot_rows(const PxRot &R, int y0, int y1) {
  for (int yy = y0; yy <= y1; yy++) {
    const float fx = hb.x0 + 0.5f - R.x, fy = yy + 0.5f - R.y;
    float lo = 0, hi = hb.x1 - hb.x0;
    pixels_span((fx * R.c + fy * R.n) * R.inv + R.ax, R.du, R.inv_du, R.ulo, R.uhi, lo, hi);
    pixels_span((fy * R.c - fx * R.n) * R.inv + R.ay, R.dv, R.inv_dv, R.by0, R.by1, lo, hi);
    if (lo > hi) continue;
    const int xa = hb.x0 + max(0, ceil_i(lo - 1)), xb = hb.x0 + min(hb.x1 - hb.x0, halo_floor(hi + 1));
    int32_t U0, V0;
    px_row(R.x, R.y, R.c, R.n, R.inv, R.ax, R.ay, yy, U0, V0);
    uint16_t *row = halo_row(yy);
    PxStep sv;
    sv.init(V0 + xa * R.DV, R.DV, xa);
    auto put = [&](int a, int b, int k) {
      if (a > b || (R.hide >> k & 1)) return;
      if (!R.blend) halo_span(row, a, b, R.col[k]);
      else for (int q = a; q <= b; q++) halo_blend(row + q, R.r5[k], R.g6[k], R.b5[k], R.A);
    };
    // По отрезкам одного цвета (DU > 0 — картинка повёрнута меньше чем на 90°): в строке клеток — подряд, пока цвет
    // тот же (поиск — одно чтение и сравнение на клетку), конец отрезка — одним делением: пиксель, где U дойдёт до
    // следующей клетки. Клетка пикселя — та же, что у перебора по клеткам (те же U, V): пиксели те же. Перебор по
    // клеткам с полным шагом на каждую стоил ~150 тактов на клетку: хвост радуги — 9,6 тыс. клеток на кадр
    {
      int rk = 0, ra = xa;
      for (int xx = xa; xx <= xb;) {
        const int i = (U0 + xx * R.DU) >> 16, j = (V0 + xx * R.DV) >> 16;
        const int xe = min(sv.next, (int32_t)xb + 1);  // the end of this row of cells (v changes there)
        int k = 0, xr = xe;
        if (j >= R.by0 && j < R.by1) {
          const int ilast = (U0 + (xe - 1) * R.DU) >> 16;  // the last cell before it
          const uint8_t *cr = R.cells + j * R.rb;
          int um = 0;  // u's column in the tail (u < 0): u mod tp, step by step
          if (i < 0 && R.tp > 0) um = i % R.tp, um += um < 0 ? R.tp : 0;
          auto cell = [&](int u) {
            int c = 0;
            if (u >= R.ulo && u < R.uhi) {
              if (u >= 0 && u < R.w) c = u & 1 ? cr[u >> 1] & 15 : cr[u >> 1] >> 4;
              else if (u < 0 && u >= -R.trail) c = um & 1 ? cr[um >> 1] & 15 : cr[um >> 1] >> 4;
              if (!c || (R.apart >> c & 1)) c = 0;
            }
            return c;
          };
          k = cell(i);
          int u = i;
          while (u < ilast) {
            if (u + 1 < 0 && R.tp > 0) um = um + 1 == R.tp ? 0 : um + 1;
            if (cell(u + 1) != k) break;
            u++;
          }
          if (u < ilast) xr = (((u + 1) << 16) - U0 + R.DU - 1) / R.DU;  // (in 32 bits: ±200 cells × 65536)
        }
        if (k != rk) put(ra, xx - 1, rk), rk = k, ra = xx;
        xx = xr;
        while (sv.next <= xx) sv.step();
      }
      put(ra, xb, rk);
    }
  }
}

// Картинка со списком искорок (halo_pixels.py пишет его с 2026-11-04): искорки — по одной клетке (с tile — в каждой
// копии, которой касается пачка), сюжет с хвостом — перебором только своих клеток. Пустое небо не стоит ничего: кот с
// искорками по экрану под углом на переходе стоил 7–9 мс на ядро — почти всё на перебор пустых клеток
static void pixels_sparse(const HaloPixels &p, const PxLook &look, int fr, float x, float y, float cell, float c,
                          float n, bool flat, uint16_t hide, int A, bool blend, const uint16_t *col, const int *r5,
                          const int *g6, const int *b5) {
  const float inv = 1 / cell, left = x - p.ax * cell, du = c * inv, dv = -n * inv;
  const int32_t DU = (int32_t)(du * 65536), DV = (int32_t)(dv * 65536);
  const int trail = look.trail;
  auto put = [&](uint16_t *row, int a, int b, int k) {
    if (a > b) return;
    if (!blend) halo_span(row, a, b, col[k]);
    else for (int q = a; q <= b; q++) halo_blend(row + q, r5[k], g6[k], b5[k], A);
  };
  // Клетка (u, v) плоскости — ровно те пиксели, что дал бы ей перебор
  auto cell_at = [&](int u, int v, int k) {
    if (flat) {
      const int xa = max(hb.x0, ceil_i(left + u * cell - 0.5f)), xb = min(hb.x1, ceil_i(left + (u + 1) * cell - 0.5f) - 1);
      if (xa > xb) return;
      const float ty = y + (v - p.ay) * cell;
      const int y0 = max(hb.y, halo_floor(ty) - 1), y1 = min(hb.y + hb.rows - 1, ceil_i(ty + cell) + 1);
      for (int yy = y0; yy <= y1; yy++)
        if (halo_floor((yy + 0.5f - y) * inv + p.ay) == v) put(halo_row(yy), xa, xb, k);
      return;
    }
    float X0 = 1e9f, X1 = -1e9f, Y0 = 1e9f, Y1 = -1e9f;
    for (int q = 0; q < 4; q++) {
      const float a = (u + (q & 1) - p.ax) * cell, b = (v + (q >> 1) - p.ay) * cell;
      const float X = x + a * c - b * n, Y = y + a * n + b * c;
      X0 = fminf(X0, X), X1 = fmaxf(X1, X), Y0 = fminf(Y0, Y), Y1 = fmaxf(Y1, Y);
    }
    const int xa = max(hb.x0, halo_floor(X0) - 1), xb = min(hb.x1, ceil_i(X1) + 1);
    const int y0 = max(hb.y, halo_floor(Y0) - 1), y1 = min(hb.y + hb.rows - 1, ceil_i(Y1) + 1);
    for (int yy = y0; yy <= y1; yy++) {
      int32_t U0, V0;
      px_row(x, y, c, n, inv, p.ax, p.ay, yy, U0, V0);
      uint16_t *row = halo_row(yy);
      int a = -1;
      for (int xx = xa; xx <= xb + 1; xx++) {
        const bool in = xx <= xb && (U0 + xx * DU) >> 16 == u && (V0 + xx * DV) >> 16 == v;
        if (in && a < 0) a = xx;
        if (!in && a >= 0) put(row, a, xx - 1, k), a = -1;
      }
    }
  };

  // 1. Искорки этого кадра: в картинке — на своих местах; с tile — в каждой копии (ряд копий сдвинут на stagger), на
  // своём месте вне клеток сюжета и полвысотой выше — внутри них (PxLook)
  if (~hide & p.apart) {
    float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;  // пачка в клетках
    for (int q = 0; q < 4; q++) {
      const float X = (q & 1 ? hb.x1 + 1 : hb.x0) - x, Y = (q & 2 ? hb.y + hb.rows : hb.y) - y;
      const float u = (X * c + Y * n) * inv + p.ax, v = (Y * c - X * n) * inv + p.ay;
      u0 = fminf(u0, u), u1 = fmaxf(u1, u), v0 = fminf(v0, v), v1 = fmaxf(v1, v);
    }
    const int st = halo_pixels_stagger(p), half = p.h / 2;
    const int tb0 = look.tile ? halo_floor(v0 / p.h) : 0, tb1 = look.tile ? halo_floor(v1 / p.h) : 0;
    const uint32_t *e0 = p.sparks + p.spark_at[fr], *e1 = p.sparks + p.spark_at[fr + 1];
    for (int tb = tb0; tb <= tb1; tb++) {
      const int ta0 = look.tile ? halo_floor((u0 + tb * st) / p.w) - 1 : 0, ta1 = look.tile ? halo_floor((u1 + tb * st) / p.w) : 0;
      for (int ta = ta0; ta <= ta1; ta++) {
        const bool base = !ta && !tb;
        const int ou = ta * p.w - tb * st, ov = tb * p.h;
        for (const uint32_t *e = e0; e < e1; e++) {
          const int i = *e & 1023, j = *e >> 10 & 1023, k = *e >> 20 & 15;
          if (hide >> k & 1 || i + ou + 1 < u0 || i + ou > u1) continue;
          const bool cols = i >= p.bx0 && i < p.bx1;
          if ((base || !(cols && j >= p.by0 && j < p.by1)) && j + ov + 1 >= v0 && j + ov <= v1) cell_at(i + ou, j + ov, k);
          if (!base && cols) {
            const int j2 = (j + p.h - half) % p.h;
            if (j2 >= p.by0 && j2 < p.by1 && j2 + ov + 1 >= v0 && j2 + ov <= v1) cell_at(i + ou, j2 + ov, k);
          }
        }
      }
    }
  }

  // 2. Сюжет с хвостом — поверх: перебор только его клеток [ulo, bx1) × [by0, by1), только его цвета
  const int ulo = trail > 0 ? min(-trail, (int)p.bx0) : p.bx0, uhi = p.bx1;
  auto body = [&](int i, int j) {
    int k = 0;
    if (i >= 0 && i < p.w) k = look.at(i, j);
    else if (i < 0 && i >= -trail) k = look.at(PxLook::pmod(i, p.tp), j);
    return look.body(k) ? k : 0;
  };
  if (flat) {
    for (int yy = hb.y; yy < hb.y + hb.rows; yy++) {
      const int j = halo_floor((yy + 0.5f - y) * inv + p.ay);
      if (j < p.by0 || j >= p.by1) continue;
      uint16_t *row = halo_row(yy);
      const int i0 = max(halo_floor((hb.x0 + 0.5f - left) * inv) - 1, ulo), i1 = min(halo_floor((hb.x1 + 0.5f - left) * inv) + 1, uhi - 1);
      if (i0 > i1) continue;
      int k = body(i0, j);
      for (int i = i0; i <= i1;) {
        int e = i + 1, ke = 0;
        while (e <= i1 && (ke = body(e, j)) == k) e++;
        if (!(hide >> k & 1)) put(row, max(hb.x0, ceil_i(left + i * cell - 0.5f)), min(hb.x1, ceil_i(left + e * cell - 0.5f) - 1), k);
        i = e, k = ke;
      }
    }
    return;
  }
  float yl = 1e9f, yh = -1e9f;  // строки, где сюжет
  for (int q = 0; q < 4; q++) {
    const float a = ((q & 1 ? uhi : ulo) - p.ax) * cell, b = ((q & 2 ? p.by1 : p.by0) - p.ay) * cell;
    const float Y = y + a * n + b * c;
    yl = fminf(yl, Y), yh = fmaxf(yh, Y);
  }
  const float inv_du = fabsf(du) > 1e-7f ? 1 / du : 0, inv_dv = fabsf(dv) > 1e-7f ? 1 / dv : 0;
  if (DU > 0) {  // (turned less than 90°: by runs of one color — px_rot_rows)
    const PxRot R{look.cells, look.rb, p.w, p.tp, trail, ulo, uhi, p.by0, p.by1, p.apart, hide, col, r5, g6, b5, A, blend,
                  x, y, c, n, inv, p.ax, p.ay, du, dv, inv_du, inv_dv, DU, DV};
    px_rot_rows(R, max(hb.y, halo_floor(yl) - 1), min(hb.y + hb.rows - 1, ceil_i(yh) + 1));
    return;
  }
  for (int yy = max(hb.y, halo_floor(yl) - 1); yy <= min(hb.y + hb.rows - 1, ceil_i(yh) + 1); yy++) {
    const float fx = hb.x0 + 0.5f - x, fy = yy + 0.5f - y;
    float lo = 0, hi = hb.x1 - hb.x0;
    pixels_span((fx * c + fy * n) * inv + p.ax, du, inv_du, ulo, uhi, lo, hi);
    pixels_span((fy * c - fx * n) * inv + p.ay, dv, inv_dv, p.by0, p.by1, lo, hi);
    if (lo > hi) continue;
    const int xa = hb.x0 + max(0, ceil_i(lo - 1)), xb = hb.x0 + min(hb.x1 - hb.x0, halo_floor(hi + 1));
    int32_t U0, V0;
    px_row(x, y, c, n, inv, p.ax, p.ay, yy, U0, V0);
    uint16_t *row = halo_row(yy);
    PxStep su, sv;
    su.init(U0 + xa * DU, DU, xa), sv.init(V0 + xa * DV, DV, xa);
    // Соседние клетки одного цвета — одним отрезком (полосы радуги — десятки клеток подряд): те же пиксели, вызовов
    // в разы меньше. rk 0 — «ничего» (hide, бит 0): не рисуется
    int rk = 0, ra = xa;
    for (int xx = xa; xx <= xb;) {
      const int i = (U0 + xx * DU) >> 16, j = (V0 + xx * DV) >> 16, e = min(min(su.next, sv.next), (int32_t)xb + 1);
      const int k = i >= ulo && i < uhi && j >= p.by0 && j < p.by1 ? body(i, j) : 0;
      if (k != rk) {
        if (!(hide >> rk & 1)) put(row, ra, xx - 1, rk);
        rk = k, ra = xx;
      }
      xx = e;
      while (su.next <= xx) su.step();
      while (sv.next <= xx) sv.step();
    }
    if (!(hide >> rk & 1)) put(row, ra, xb, rk);
  }
}

void halo_pixels(const HaloPixels &p, int frame, float x, float y, float cell, float angle, float alpha, uint16_t hide,
                 bool on_black, int trail, bool tile) {
  if (cell <= 0 || alpha <= 0.004f || p.frames <= 0) return;
  const int rb = (p.w + 1) / 2;
  if (p.tp <= 0) trail = 0;
  const PxLook look{p, p.cells + (frame % p.frames) * rb * p.h, rb, max(0, trail), tile};
  const float c = cosf(angle), n = sinf(angle), inv = 1 / cell;
  // Где картинка на экране (углы повёрнутого прямоугольника с хвостом) — строки этой пачки; искорки по всему экрану —
  // вся пачка
  int ya = hb.y, yb = hb.y + hb.rows - 1;
  if (!tile) {
    float y0 = 1e9f, y1 = -1e9f;
    for (int k = 0; k < 4; k++) {
      const float u = ((k & 1 ? p.w : -look.trail) - p.ax) * cell, v = ((k & 2 ? p.h : 0) - p.ay) * cell;
      const float Y = y + u * n + v * c;
      y0 = fminf(y0, Y), y1 = fmaxf(y1, Y);
    }
    ya = max(ya, halo_floor(y0)), yb = min(yb, ceil_i(y1));
  }
  if (ya > yb) return;
  // Цвета в порядке дисплея; на чёрном прозрачность — тусклым цветом, иначе смешиванием
  const int A = (int)(halo_clamp01(alpha) * 256 + 0.5f);
  const bool blend = A < 255 && !on_black;
  uint16_t col[16];
  int r5[16], g6[16], b5[16];
  for (int k = 0; k < 16; k++) {
    const uint32_t rgb = A < 255 && on_black ? halo_dim(p.palette[k], A) : p.palette[k];
    col[k] = halo_565(rgb), r5[k] = rgb >> 19 & 31, g6[k] = rgb >> 10 & 63, b5[k] = rgb >> 3 & 31;
  }
  hide |= 1;
  if (p.sparks && p.spark_at && cell > 1.001f) {
    pixels_sparse(p, look, frame % p.frames, x, y, cell, c, n, fabsf(angle) < 1e-6f, hide, A, blend, col, r5, g6, b5);
    return;
  }
  if (fabsf(angle) < 1e-6f) {  // без поворота: клетка i — пиксели с центром в [x + (i − ax)·cell, … + cell)
    const float left = x - p.ax * cell;
    for (int yy = ya; yy <= yb; yy++) {
      const int j = halo_floor((yy + 0.5f - y) * inv + p.ay);
      if (!tile && (j < 0 || j >= p.h)) continue;
      uint16_t *row = halo_row(yy);
      // только клетки отрезка этой пачки (он уже внутри круга экрана), по клетке с запасом: на границе клетки деление
      // во float даёт −15,0000007 вместо −15 — и клетка у края отрезка не рисовалась бы (пиксель оставался чёрным)
      int i0 = halo_floor((hb.x0 + 0.5f - left) * inv) - 1, i1 = halo_floor((hb.x1 + 0.5f - left) * inv) + 1;
      if (!tile) i0 = max(i0, -look.trail), i1 = min(i1, p.w - 1);
      if (i0 > i1) continue;
      int k = look(i0, j);
      for (int i = i0; i <= i1;) {
        int e = i + 1, ke = 0;  // клетки того же цвета подряд — одним отрезком
        while (e <= i1 && (ke = look(e, j)) == k) e++;
        const int xa = max(hb.x0, ceil_i(left + i * cell - 0.5f)), xb = min(hb.x1, ceil_i(left + e * cell - 0.5f) - 1);
        if (!(hide >> k & 1) && xa <= xb) {
          if (!blend) halo_span(row, xa, xb, col[k]);
          else for (int xx = xa; xx <= xb; xx++) halo_blend(row + xx, r5[k], g6[k], b5[k], A);
        }
        i = e, k = ke;
      }
    }
    return;
  }
  // На пиксель вправо: u += c / cell, v −= n / cell; на строку вниз: u += n / cell, v += c / cell
  const float du = c * inv, dv = -n * inv;
  const float inv_du = fabsf(du) > 1e-7f ? 1 / du : 0, inv_dv = fabsf(dv) > 1e-7f ? 1 / dv : 0;
  const int32_t DU = (int32_t)(du * 65536), DV = (int32_t)(dv * 65536);
  for (int yy = ya; yy <= yb; yy++) {
    const float fx = hb.x0 + 0.5f - x, fy = yy + 0.5f - y;
    const float u0 = (fx * c + fy * n) * inv + p.ax, v0 = (fy * c - fx * n) * inv + p.ay;
    float lo = 0, hi = hb.x1 - hb.x0;
    if (!tile) {
      pixels_span(u0, du, inv_du, -look.trail, p.w, lo, hi);
      pixels_span(v0, dv, inv_dv, 0, p.h, lo, hi);
    }
    if (lo > hi) continue;
    // (с пикселем запаса: точная граница — проверка клетки ниже)
    const int xa = hb.x0 + max(0, ceil_i(lo - 1)), xb = hb.x0 + min(hb.x1 - hb.x0, halo_floor(hi + 1));
    // Клетка пикселя — от левого края экрана, в целых: одна и та же, с какого бы места ни начался отрезок пачки (иначе
    // при частичной перерисовке пиксели на границах клеток выходили бы другими, чем при полной)
    const float ux = (0.5f - x) * c + fy * n, vx = fy * c - (0.5f - x) * n;
    int32_t U = halo_floor((ux * inv + p.ax) * 65536) + xa * DU, V = halo_floor((vx * inv + p.ay) * 65536) + xa * DV;
    uint16_t *row = halo_row(yy);
    // Клетками, а не по пикселю: от пикселя — сколько пикселей подряд ещё в той же клетке (U, V растут на DU, DV за
    // пиксель — граница считается точно, в целых: те же пиксели, что и по одному), её цвет — одним отрезком, пустое
    // («ничего») — пропуском. До 2026-11-04 — по пикселю: кот с искорками по экрану под углом на переходе — 9 мс на ядро
    int rk = 0, ra = xa;  // (соседние клетки одного цвета — одним отрезком, как в pixels_sparse)
    auto flush = [&](int x1) {
      if (hide >> rk & 1 || ra > x1) return;
      if (!blend) halo_span(row, ra, x1, col[rk]);
      else for (int q = ra; q <= x1; q++) halo_blend(row + q, r5[rk], g6[rk], b5[rk], A);
    };
    for (int xx = xa; xx <= xb;) {
      const int i = U >> 16, j = V >> 16;  // (сдвиг отрицательного — вниз, как floor)
      int run = xb - xx + 1;
      if (DU > 0) run = min(run, (int)(((i + 1) * 65536 - U + DU - 1) / DU));
      else if (DU < 0) run = min(run, (int)((U - i * 65536) / -DU) + 1);
      if (DV > 0) run = min(run, (int)(((j + 1) * 65536 - V + DV - 1) / DV));
      else if (DV < 0) run = min(run, (int)((V - j * 65536) / -DV) + 1);
      const int k = tile || !(i < -look.trail || i >= p.w || (unsigned)j >= (unsigned)p.h) ? look(i, j) : 0;
      if (k != rk) flush(xx - 1), rk = k, ra = xx;
      xx += run, U += run * DU, V += run * DV;
    }
    flush(xb);
  }
}
