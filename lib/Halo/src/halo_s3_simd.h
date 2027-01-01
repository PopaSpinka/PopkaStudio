// The ESP32-S3's vector unit (PIE: eight 128-bit registers, q0–q7) for the loops the drawing spends its time in. Each one
// gives the very same pixels as the plain loop beside which it is called — the plain one stays: for the other chips, for
// the page, and here for short runs and the ends of a row. `bench simd` compares the fills with the formula on the board.
// 1 Jan 2027, on an S3 at 240 MHz, cycles a pixel, before and after: a translucent row of 368 pixels 23 → 3.8, a solid
// one 0.8 → 0.4, the 2.06's turn held wide 5.1 → 1.1.
//
// What holds for all of them:
//   * a load or a store takes its address without the low 4 bits: whole 16-byte blocks only, never a pixel more than
//     was asked — the other core may be drawing right beside;
//   * only tasks may call them: the system keeps the q registers for a task, not for an interrupt;
//   * not inside a loop of the compiler's: `loopnez` takes the chip's one set of loop registers, and it is not told. Each
//     is called from a function of its own (noinline) or from straight code.
#pragma once

#include <Arduino.h>
#include "halo_board.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(__EMSCRIPTEN__)
#define HALO_S3_SIMD 1

// ---------- One colour or a pattern of 4 pixels, `blocks` × 8 pixels from p (at 16 bytes) ----------
static inline __attribute__((always_inline)) void halo_s3_set(uint16_t *p, int blocks, uint32_t w0, uint32_t w1) {
  asm volatile(
      "ee.movi.32.q q0, %[w0], 0\n"
      "ee.movi.32.q q0, %[w1], 1\n"
      "ee.movi.32.q q0, %[w0], 2\n"
      "ee.movi.32.q q0, %[w1], 3\n"
      "loopnez %[n], 1f\n"
      "ee.vst.128.ip q0, %[p], 16\n"
      "1:\n"
      : [p] "+r"(p)
      : [n] "r"(blocks), [w0] "r"(w0), [w1] "r"(w1)
      : "memory");
}

// ---------- px = (px · na + f) / 32 in each channel, `blocks` × 16 pixels from p (at 16 bytes) ----------
// f — the colour's part and the 4×4 pattern's threshold (halo_mix_span, halo_draw.cpp). Each channel has its own 16-bit
// lanes and its sum 40 bits of the accumulator: nothing is rounded before the end. 2.6 cycles a pixel
struct alignas(16) HaloMixK {
  uint16_t k[8][8];  // (in the order the loop reads them: a mask, na, its colour; a mask, its colour; … — halo_s3_mix_set)
};
// r, g, b — the colour's parts in 1/32 of a level; t — the row's thresholds, eight columns from the first pixel on
static inline __attribute__((always_inline)) void halo_s3_mix_set(HaloMixK &K, uint32_t na, uint32_t r, uint32_t g, uint32_t b, const uint16_t *t) {
  constexpr bool SWAP = HALO_PX((uint16_t)0x00FF) == 0xFF00;
  const uint32_t c[4] = {SWAP ? 0x00F8 | na << 16 : 0x07E0 | na << 16, SWAP ? r | 0x07E0u << 16 : g | 0x001Fu << 16,
                         SWAP ? g | 0x001Fu << 16 : b | 0x00F8u << 16, SWAP ? b : r};
  const uint16_t *from = (const uint16_t *)c;
  uint16_t *to = K.k[0];
#define HALO_S3_ONE "ee.vldbc.16.ip q1, %[c], 2\n" "ee.vst.128.ip q1, %[k], 16\n"
#define HALO_S3_COLOUR(shift) "ee.vldbc.16.ip q1, %[c], 2\n" shift "ee.vadds.s16 q1, q1, q2\n" "ee.vsl.32 q1, q1\n" "ee.vst.128.ip q1, %[k], 16\n"
  if (SWAP)
    asm volatile("ee.vld.128.ip q2, %[t], 0\n" "ee.vldbc.16.ip q0, %[c], 2\n" "ee.vst.128.ip q0, %[k], 16\n" HALO_S3_ONE
                 HALO_S3_COLOUR("ssai 3\n") HALO_S3_ONE HALO_S3_COLOUR("ssai 5\n") HALO_S3_ONE HALO_S3_COLOUR("ssai 0\n")
                 "ee.vst.128.ip q0, %[k], 0\n"
                 : [c] "+r"(from), [k] "+r"(to) : [t] "r"(t) : "memory");
  else
    asm volatile("ee.vld.128.ip q2, %[t], 0\n" "ee.vldbc.16.ip q0, %[c], 2\n" "ee.vst.128.ip q0, %[k], 16\n" HALO_S3_ONE
                 HALO_S3_COLOUR("ssai 5\n") HALO_S3_ONE HALO_S3_COLOUR("ssai 0\n") HALO_S3_ONE HALO_S3_COLOUR("ssai 3\n")
                 "ee.vst.128.ip q0, %[k], 0\n"
                 : [c] "+r"(from), [k] "+r"(to) : [t] "r"(t) : "memory");
#undef HALO_S3_ONE
#undef HALO_S3_COLOUR
}
static inline __attribute__((always_inline)) void halo_s3_mix(uint16_t *p, int blocks, const HaloMixK *K) {
  const uint16_t *k = K->k[0];
  // The panel's byte order (the high byte first): red lies whole in the low byte — taken before the bytes are turned,
  // green and blue after. The boards whose pixels lie as they are: the other way round
  constexpr bool SWAP = HALO_PX((uint16_t)0x00FF) == 0xFF00;
  const int s8 = 8, s10 = 10, s5 = 5;
#define HALO_S3_TURN(a, b) "ee.vunzip.8 " a ", " b "\n" "ee.vzip.8 " b ", " a "\n"  // (bytes turned: a's pixels are in b, b's in a)
  if (SWAP)
    asm volatile(
        "ee.vld.128.ip q2, %[k], 16\n"
        "ee.vld.128.ip q3, %[k], 16\n"
        "loopnez %[n], 1f\n"
        "ee.vld.128.ip q0, %[p], 16\n"
        "ee.vld.128.ip q1, %[p], -16\n"
        "ee.andq q4, q0, q2\n"  // red of pixels 0–7 (<< 3)
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q4, q3\n"
        "ee.andq q5, q1, q2\n"
        "ee.srcmb.s16.qacc q4, %[s8], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], 16, q5, q3\n"
        "ee.vunzip.8 q0, q1\n"
        "ee.srcmb.s16.qacc q5, %[s8], 0\n"
        "ee.vzip.8 q1, q0\n"    // (q1 — pixels 0–7, q0 — 8–15, as 565)
        "ee.andq q6, q1, q2\n"  // green (<< 5)
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q6, q3\n"
        "ee.andq q7, q0, q2\n"
        "ee.srcmb.s16.qacc q6, %[s10], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], 16, q7, q3\n"
        "ssai 6\n"
        "ee.srcmb.s16.qacc q7, %[s10], 0\n"
        "ee.vsl.32 q4, q4\n"
        "ee.vsl.32 q5, q5\n"
        "ee.orq q4, q4, q6\n"
        "ee.orq q5, q5, q7\n"
        "ee.andq q1, q1, q2\n"  // blue
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q1, q3\n"
        "ee.andq q0, q0, q2\n"
        "ee.srcmb.s16.qacc q1, %[s5], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], -80, q0, q3\n"
        "ssai 5\n"
        "ee.srcmb.s16.qacc q0, %[s5], 0\n"
        "ee.vsl.32 q4, q4\n"
        "ee.vsl.32 q5, q5\n"
        "ee.orq q4, q4, q1\n"
        "ee.orq q5, q5, q0\n"
        HALO_S3_TURN("q4", "q5")
        "ee.vst.128.ip q5, %[p], 16\n"
        "ee.vst.128.ip q4, %[p], 16\n"
        "1:\n"
        : [p] "+r"(p), [k] "+r"(k)
        : [n] "r"(blocks), [s8] "r"(s8), [s10] "r"(s10), [s5] "r"(s5)
        : "memory");
  else  // (green and blue first, as the pixels lie; then the bytes turned — for red alone. The constants: green, blue, red)
    asm volatile(
        "ee.vld.128.ip q2, %[k], 16\n"
        "ee.vld.128.ip q3, %[k], 16\n"
        "loopnez %[n], 1f\n"
        "ee.vld.128.ip q0, %[p], 16\n"
        "ee.vld.128.ip q1, %[p], -16\n"
        "ee.andq q4, q0, q2\n"  // green (<< 5)
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q4, q3\n"
        "ee.andq q5, q1, q2\n"
        "ee.srcmb.s16.qacc q4, %[s10], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], 16, q5, q3\n"
        "ssai 5\n"
        "ee.srcmb.s16.qacc q5, %[s10], 0\n"
        "ee.vsl.32 q4, q4\n"
        "ee.vsl.32 q5, q5\n"
        "ee.andq q6, q0, q2\n"  // blue
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q6, q3\n"
        "ee.andq q7, q1, q2\n"
        "ee.srcmb.s16.qacc q6, %[s5], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], 16, q7, q3\n"
        "ee.orq q4, q4, q6\n"
        "ee.srcmb.s16.qacc q7, %[s5], 0\n"
        "ee.orq q5, q5, q7\n"
        HALO_S3_TURN("q0", "q1")
        "ee.andq q1, q1, q2\n"  // red (<< 3), pixels 0–7
        "ee.ldqa.u16.128.ip %[k], 0\n"
        "ee.vmulas.u16.qacc q1, q3\n"
        "ee.andq q0, q0, q2\n"
        "ee.srcmb.s16.qacc q1, %[s8], 0\n"
        "ee.ldqa.u16.128.ip %[k], 16\n"
        "ee.vmulas.u16.qacc.ld.ip q2, %[k], -80, q0, q3\n"
        "ssai 11\n"
        "ee.srcmb.s16.qacc q0, %[s8], 0\n"
        "ee.vsl.32 q1, q1\n"
        "ee.vsl.32 q0, q0\n"
        "ee.orq q4, q4, q1\n"
        "ee.orq q5, q5, q0\n"
        "ee.vst.128.ip q4, %[p], 16\n"
        "ee.vst.128.ip q5, %[p], 16\n"
        "1:\n"
        : [p] "+r"(p), [k] "+r"(k)
        : [n] "r"(blocks), [s8] "r"(s8), [s10] "r"(s10), [s5] "r"(s5)
        : "memory");
#undef HALO_S3_TURN
}

// ---------- Two rows of `blocks` × 8 pixels turned by 90°: pixel i of a and of b side by side, one pair a line ----------
// a, b — at 16 bytes; to — where pair 0 of the first eight goes, next — bytes from eight pairs to the next eight,
// at[i] — where pair i of eight lies, in pairs from `to` (never below it)
static inline __attribute__((always_inline)) void halo_s3_turn2(const uint16_t *a, const uint16_t *b, uint32_t *to, int blocks, int next,
                                                                const uint16_t *at) {
  asm volatile(
      "ee.vld.128.ip q2, %[at], 0\n"
      "loopnez %[n], 1f\n"
      "ee.vld.128.ip q0, %[a], 16\n"
      "ee.vld.128.ip q1, %[b], 16\n"
      "nop\n"
      "ee.vzip.16 q0, q1\n"
      "ee.stxq.32 q0, q2, %[to], 0, 0\n"
      "ee.stxq.32 q0, q2, %[to], 1, 1\n"
      "ee.stxq.32 q0, q2, %[to], 2, 2\n"
      "ee.stxq.32 q0, q2, %[to], 3, 3\n"
      "ee.stxq.32 q1, q2, %[to], 0, 4\n"
      "ee.stxq.32 q1, q2, %[to], 1, 5\n"
      "ee.stxq.32 q1, q2, %[to], 2, 6\n"
      "ee.stxq.32 q1, q2, %[to], 3, 7\n"
      "add %[to], %[to], %[next]\n"
      "1:\n"
      : [a] "+r"(a), [b] "+r"(b), [to] "+r"(to)
      : [n] "r"(blocks), [next] "r"(next), [at] "r"(at)
      : "memory");
}
#endif
