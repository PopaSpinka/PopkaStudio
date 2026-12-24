// Waveshare ESP32-S3-GEEK: an ESP32-S3RH2 (dual-core Xtensa LX7 at 240 MHz, 16 MB QIO flash, 2 MB QSPI PSRAM),
// a 1.14″ 240 × 135 IPS LCD (ST7789, 4-wire SPI), a microSD slot (SD_MMC), and a BOOT button on GPIO 0.
// No touch panel, no battery, no speaker, no microphones, no motion sensor, no RGB LED.
//
// The screen is used either way up: wide (240 × 135, the default — USB dongle upright) or tall (135 × 240,
// -DHALO_PORTRAIT — the panel turns the picture itself via MADCTL). A project picks one; each is its own build.
#pragma once

#ifdef HALO_PORTRAIT
#define HALO_W 135
#define HALO_H 240
#else
#define HALO_W 240
#define HALO_H 135
#endif
#define HALO_ROWS 16                                // rows in a band
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_HOT IRAM_ATTR __attribute__((noinline))  // hot drawing code — in internal memory
#define HALO_PX(c) __builtin_bswap16(c)             // a pixel in memory: the panel takes the high byte first
#define HALO_CPU_MHZ 240
#define HALO_TLS __thread
#define HALO_COMPACT 1     // a small rectangle: screens are laid out from HALO_W and HALO_H
#define HALO_NO_SPEAKER 1  // no sound on this board
#define HALO_ONE_BUTTON 1  // single-button navigation: click = next screen, double-click = action/home, long = sleep/AOD
