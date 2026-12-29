// Which board this build is for. Everything board-specific lives in ports/<board>/ (ports/README.md); this file only
// picks the one being built. The browser engine (studio/engine) previews the round watch for now.
//
// A chip family with one board is known by the chip. A second board on the same chip is named by the build:
// -DHALO_BOARD_<NAME> (its passport's "defines" — studio.py puts them on the compiler's line, engine/build.sh too).
#pragma once

#if defined(HALO_BOARD_WT32SC01P)  // WT32-SC01 Plus: an ESP32-S3 too, so the chip alone does not tell
#include "ports/s3_wt32sc01p/board.h"
#elif defined(HALO_BOARD_C6LCD147)  // Waveshare ESP32-C6-LCD-1.47: 172 × 320 ST7789 on SPI, one core, no PSRAM
#include "ports/c6_lcd147/board.h"
#elif defined(HALO_BOARD_S3GEEK)  // Waveshare ESP32-S3-GEEK: 240 × 135 ST7789 on SPI, 2 MB PSRAM, no touch
#include "ports/s3_geek/board.h"
#elif defined(HALO_BOARD_GUITION4848)  // GUITION ESP32-4848S040: a 4″ 480 × 480 ST7701 panel, an ESP32-S3 as well
#include "ports/s3_guition4848/board.h"
#elif defined(HALO_BOARD_LCD4B)  // Waveshare ESP32-S3-Touch-LCD-4B: an ESP32-S3 as well
#include "ports/s3_lcd4b/board.h"
#elif defined(HALO_BOARD_AMOLED175G)  // Waveshare ESP32-S3-Touch-AMOLED-1.75 / -G: the round 1.75C's port, its own pins
#include "ports/s3_amoled175/board.h"
#elif defined(HALO_BOARD_AMOLED206)  // Waveshare ESP32-S3-Touch-AMOLED-2.06: the 1.75C's chips, 410 × 502, its own pins
#include "ports/s3_amoled175/board.h"
#elif defined(HALO_BOARD_AMOLED18)  // Waveshare ESP32-S3-Touch-AMOLED-1.8, V2 (CO5300, CST820): 368 × 448
#include "ports/s3_amoled175/board.h"
#elif defined(HALO_BOARD_AMOLED143C)  // Waveshare ESP32-S3-Touch-AMOLED-1.43C: the round 1.75C's panel and codecs, its own
#include "ports/s3_amoled175/board.h"  // pins, a CST820 touch, no power chip, no motion sensor
#elif defined(HALO_BOARD_LCD183)  // Waveshare ESP32-S3-Touch-LCD-1.83: the 1.8's chips, but a 240 × 284 ST7789 LCD on SPI
#include "ports/s3_amoled175/board.h"
#elif defined(HALO_BOARD_LCD185B)  // Waveshare ESP32-S3-Touch-LCD-1.85B: a 360 × 360 round ST77916 LCD on QSPI, 16 MB flash
#include "ports/s3_amoled175/board.h"
#elif defined(HALO_BOARD_RP2350_AMOLED18)  // Waveshare RP2350-Touch-AMOLED-1.8, V2: the 1.8's glass on a Raspberry Pi RP2350
#include "ports/rp2350_amoled18/board.h"
#elif defined(HALO_WEB_BOARD_P4) || CONFIG_IDF_TARGET_ESP32P4  // (HALO_WEB_BOARD_P4: the browser engine of this board)
#include "ports/p4_lcd7/board.h"
#elif defined(__EMSCRIPTEN__) || CONFIG_IDF_TARGET_ESP32S3
#include "ports/s3_amoled175/board.h"
#else
#error "Halo: no port for this board yet (lib/Halo/src/ports/README.md)"
#endif
