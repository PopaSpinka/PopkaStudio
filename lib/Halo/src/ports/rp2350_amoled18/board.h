// Waveshare RP2350-Touch-AMOLED-1.8, V2 (CO5300 panel, CST820 touch): the numbers every part of Halo needs to know about
// this board. The first board here that is not an ESP32: a Raspberry Pi RP2350A — two Cortex-M33 cores at 150 MHz, 520 KB
// of RAM, 16 MB of flash, no PSRAM, no Wi-Fi and no Bluetooth. The glass, the panel, the touch and the chips around are
// the ESP32-S3-Touch-AMOLED-1.8 V2's (ports/s3_amoled175, HALO_BOARD_AMOLED18), so the screens are laid out the same.
//
// The firmware is written for ESP-IDF: what it takes from there (esp_timer, heap_caps, Preferences, the critical
// sections with a lock…) is given by the small headers in esp/ — the board's passport puts that folder on the compiler's
// path ("includes"), no other board sees it.
#pragma once

#define HALO_RP2350 1  // the chip's family: no ESP-IDF under the firmware
#define HALO_W 368
#define HALO_H 448
#define HALO_GLASS_R 102  // the glass's round corners — the ESP32-S3 1.8's
#define HALO_PANEL_W HALO_W
#define HALO_PANEL_H HALO_H
#define HALO_ROWS 16  // rows in a band
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_PX(c) __builtin_bswap16(c)  // a pixel in memory: the panel takes the high byte first
#define HALO_CPU_MHZ 150
#define HALO_TLS __thread  // (one block a core — the SDK's: each core draws in one task, pinned to it)
#ifdef __EMSCRIPTEN__
#define HALO_HOT __attribute__((noinline))
#else
// Hot drawing code — in RAM: the flash is read through a 16 KB cache that both cores share
#define HALO_STR2(x) #x
#define HALO_STR(x) HALO_STR2(x)
#define HALO_HOT __attribute__((noinline, section(".time_critical.halo." HALO_STR(__COUNTER__))))
#endif

#define HALO_COMPACT 1  // a small rectangle …
#define HALO_WATCH 1    // … and a watch: the ESP32-S3 1.8's layouts
#define HALO_ONE_MIC 1  // one microphone (the ES8311's)
#define HALO_NO_PSRAM 1  // 520 KB in all: what needs megabytes is not offered (the passport), what can be smaller is
#define HALO_NO_RADIO 1  // no Wi-Fi, no Bluetooth on the board
// The ESP32-S3 1.8's panel (the same one) misdraws the first column of a window that starts inside a row: every
// redraw's window starts at the row's first column (ports/s3_amoled175/board.h)
#define HALO_WINDOW_X0 1
