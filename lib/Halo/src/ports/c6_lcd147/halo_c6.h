// The Waveshare ESP32-C6-LCD-1.47's own declarations: its pins and what its files give each other. Other boards never
// see this file.
#pragma once

#include "halo_internal.h"
#include "../esp32_common/halo_esp32.h"

// The board's pins (Waveshare's schematic, boards/c6lcd147/hardware.md)
// LCD: ST7789, SPI (write only). The TF card shares MOSI and SCLK (its CS is GPIO4: kept high, the card ignores the bus)
#define HALO_PIN_LCD_MOSI 6
#define HALO_PIN_LCD_SCLK 7
#define HALO_PIN_LCD_CS 14
#define HALO_PIN_LCD_DC 15
#define HALO_PIN_LCD_RST 21
#define HALO_PIN_LCD_BL 22  // through a transistor: high — light
#define HALO_PIN_SD_CS 4
#define HALO_PIN_SD_MISO 5
#define HALO_PIN_BOOT 9     // the BOOT button (to ground, a 10K pull-up on the board)
#define HALO_PIN_RGB 8      // the WS2812B colour LED

// The panel's 240 × 320 memory: the glass shows columns 34..205 (the tall way; rows the wide way)
#define HALO_C6_OFFSET 34

// The SPI clock. The pins go through the GPIO matrix (GPIO6/7 are not the SPI's own pins on the C6, and MOSI/SCLK are
// swapped against them): 80 MHz writes still work there — the maker's examples run at 80 MHz
#ifndef HALO_C6_SPI_HZ
#define HALO_C6_SPI_HZ 80000000
#endif

// ---------- The display (halo_c6_display.cpp) ----------
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();                         // a free DMA buffer (waits while all are queued)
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

// ---------- The rest (halo_c6_system.cpp) ----------
void hp_frame_end();  // the engine, once the frame is on the screen: asked to sleep — "pretend" and watch the wake-ups
void hs_begin();      // the BOOT button and the colour LED (off)
