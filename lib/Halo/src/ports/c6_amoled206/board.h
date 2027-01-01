// Waveshare ESP32-C6-Touch-AMOLED-2.06: one 160 MHz core, no PSRAM.
// The port rotates logical row bands in software; the panel is always 410 × 502.
#pragma once

#define HALO_PANEL_W 410
#define HALO_PANEL_H 502
#ifdef HALO_LANDSCAPE
#define HALO_W 502
#define HALO_H 410
#define HALO_WATCH_WIDE 1
#else
#define HALO_W 410
#define HALO_H 502
#define HALO_WATCH 1
#endif
#define HALO_ROWS 16
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_GLASS_R 114
#define HALO_HOT IRAM_ATTR __attribute__((noinline))
#define HALO_PX(c) __builtin_bswap16(c)
#define HALO_CPU_MHZ 160
#ifdef __EMSCRIPTEN__
#define HALO_TLS __thread
#else
#define HALO_TLS
#endif
#define HALO_COMPACT 1
#define HALO_ONE_CORE 1
