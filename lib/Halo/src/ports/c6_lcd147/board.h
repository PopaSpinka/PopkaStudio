// Waveshare ESP32-C6-LCD-1.47: an ESP32-C6 (one RISC-V core at 160 MHz, 512 KB of RAM, no PSRAM, 4 MB of flash), a
// 1.47″ 172 × 320 LCD (ST7789, SPI). No touch, no battery, no sound: a small screen with Wi-Fi 6 and Bluetooth 5 that
// can run together (the chip shares its one radio between them). The numbers every part of Halo needs to know.
//
// The screen is used either way up: tall (172 × 320, the panel's own) or wide (320 × 172, -DHALO_LANDSCAPE — the panel
// turns the picture itself, MADCTL). A project picks one; each is its own build.
#pragma once

#ifdef HALO_LANDSCAPE
#define HALO_W 320
#define HALO_H 172
#else
#define HALO_W 172
#define HALO_H 320
#endif
#define HALO_ROWS 16                                // rows in a band
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_HOT IRAM_ATTR __attribute__((noinline))  // hot drawing code — in internal memory
#define HALO_PX(c) __builtin_bswap16(c)             // a pixel in memory: the panel takes the high byte first
#define HALO_CPU_MHZ 160
// One drawing task (one core): the band needs no copy per task — and the C6's linker has no GOT for an extern
// thread-local (".got.plt" discarded at the link). The page's engine keeps its own (studio/engine/halo_web.cpp)
#ifdef __EMSCRIPTEN__
#define HALO_TLS __thread
#else
#define HALO_TLS
#endif
#define HALO_COMPACT 1     // a small rectangle: screens are laid out from HALO_W and HALO_H
#define HALO_NO_SPEAKER 1  // no sound on this board
#define HALO_ONE_CORE 1    // one core: the frame engine draws every band itself (no helper)
#define HALO_COEX 1        // Wi-Fi and Bluetooth fit together (no PSRAM, but no 15 KB band buffers either: bt.h)
