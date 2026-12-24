// The Waveshare ESP32-S3-GEEK's own declarations: its pins and what its files give each other. Other boards never
// see this file.
#pragma once

#include "halo_internal.h"
#include "../esp32_common/halo_esp32.h"

// The board's pins (Waveshare ESP32-S3-GEEK schematic)
// LCD: ST7789, 4-wire SPI (write only, no TE line)
#define HALO_PIN_LCD_BL 7    // through an SS8050 transistor: high — light (PWM)
#define HALO_PIN_LCD_DC 8
#define HALO_PIN_LCD_RST 9
#define HALO_PIN_LCD_CS 10
#define HALO_PIN_LCD_MOSI 11
#define HALO_PIN_LCD_SCLK 12
// User / BOOT button (active low, pulled up)
#define HALO_PIN_BOOT 0
// TF / microSD card slot (native 4-bit SD_MMC, separate from the LCD SPI bus; documented for custom pieces/screens —
// HALO_SD_* is intentionally not defined in board.h because this board has no speaker for music_sd.h)
#define HALO_PIN_SD_CLK 36
#define HALO_PIN_SD_CMD 35
#define HALO_PIN_SD_D0 37
#define HALO_PIN_SD_D1 33
#define HALO_PIN_SD_D2 38
#define HALO_PIN_SD_D3 34

// The SPI clock: 40 MHz is a conservative default for ST7789; tunable live up to 80 MHz via "lcd mhz N"
#ifndef HALO_S3GEEK_SPI_HZ
#define HALO_S3GEEK_SPI_HZ 40000000
#endif

// ---------- The display (halo_s3geek_display.cpp) ----------
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();                         // a free DMA buffer (waits while all are queued)
void hd_buffer2(uint16_t **a, uint16_t **b);   // two at once — the next one and the one after (two hd_send in order)
void hd_send(int x0, int y, int w, int rows);  // the buffer hd_buffer gave — into the queue (does not wait)
void hd_wait_idle();                           // everything is on the display
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);  // wait until the frame clock's counter reaches count
void hd_te_snapshot(uint32_t *count, uint32_t *rise);  // the last tick's number and its time, as a pair
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();
void hd_set_brightness(uint8_t level);  // between frames (the engine calls it)
void hd_set_power(bool on);             // the panel is seen / dark — between frames too
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);  // the output queue — for sys
void hd_regs(char *out, int n);                       // the bus in a line — for sys

// ---------- The rest (halo_s3geek_system.cpp) ----------
void hp_frame_end();  // the engine, once the frame is on the screen: asked to sleep — "pretend" and watch the wake-ups
void hs_begin();      // the BOOT button (GPIO 0)
