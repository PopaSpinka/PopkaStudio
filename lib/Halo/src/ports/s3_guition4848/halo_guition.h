// The GUITION ESP32-4848S040 board's own declarations: its pins and what its files give each other. Other boards never
// see this file. The board: boards/guition4848/hardware.md.
//
// A 4″ 480 × 480 ST7701 panel on the S3's 16-bit RGB bus, GT911 touch on I2C — the Waveshare 4B's chips wired to other
// pins, with no expander and no power chip: the panel's 3-wire SPI and the backlight are on the processor's own pins, and
// the touch chip has no reset line (its address is picked by the board's straps — asked 0x5D, then 0x14).
#pragma once

#include "halo_internal.h"
#include "../esp32_common/halo_esp32.h"

// The board's pins (GUITION's schematic and Arduino_GFX's ESP32_4848S040 example)
#define HALO_PIN_BL 38    // the backlight: a boost driver switched by PWM, high — lit
// There is no BOOT button to read: GPIO0 is the panel's red LSB (R4), and pulling it up (INPUT_PULLUP) turns every black
// pixel into dark red — the first bug this port had. The board's one button is wired to the chip's reset/BOOT strap only.
#define HALO_NO_BOOT 1
// The panel's 3-wire SPI — its own pins here, not an expander: 9 bits a word (D/C, then 8 bits MSB first)
#define HALO_PIN_LCD_CS 39
#define HALO_PIN_LCD_SCK 48
#define HALO_PIN_LCD_MOSI 47
// The RGB bus: DE, VSYNC, HSYNC, PCLK and 16 data lines (B0-B4, G0-G5, R0-R4)
#define HALO_PIN_DE 18
#define HALO_PIN_VSYNC 17
#define HALO_PIN_HSYNC 16
#define HALO_PIN_PCLK 21
#define HALO_LCD_DATA_PINS {4, 5, 6, 7, 15, 8, 20, 3, 46, 9, 10, 11, 12, 13, 14, 0}
// The touch chip's I2C (GT911 at 0x5D; the same bus for the sketch's i2c)
#define HALO_PIN_SDA 19
#define HALO_PIN_SCL 45

// ---------- The I2C bus (halo_guition_display.cpp: it starts first, the touch chip rides on it) ----------
struct i2c_master_bus_t;
struct i2c_master_dev_t;
i2c_master_bus_t *hg_bus();                  // the bus (nullptr — did not start)
i2c_master_dev_t *hg_device(uint8_t addr);   // one more device on it (400 kHz), nullptr — no answer

// ---------- The display (halo_guition_display.cpp) ----------
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();                         // a free DMA buffer (waits while all are queued)
void hd_buffer2(uint16_t **a, uint16_t **b);    // two at once — the next one and the one after (two hd_send in order)
// The DMA writes PSRAM in blocks of HD_BURST bytes: a span's start and width are multiples of HD_SPAN pixels
#ifndef HD_ISR_CORE
#define HD_ISR_CORE 0  // the core that takes the display's interrupts (bounce fills: each has a 0.3 ms deadline)
#endif
#define HD_BURST 64
#define HD_SPAN (HD_BURST / 2)
void hd_send(int x0, int y, int w, int rows);  // the buffer hd_buffer gave — into the frame buffer (queued, does not wait);
                                               // x0 and w — multiples of HD_SPAN
void hd_wait_idle();                           // everything is in the frame buffer
// "TE" here is the start of a pass over the frame buffer (the fill of its first rows): the next pass shows what is written
// into a band after this one has read it
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);  // wait until the pass counter reaches count
void hd_te_snapshot(uint32_t *count, uint32_t *rise);  // the latest pass's number and its time, as a pair
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();                      // from a pass's start to the LCD showing its first row
// A band of a frame begun at pass `pass` may go into the frame buffer: that pass has read its rows [0, rows) — or it is
// over (the next one, which shows the frame, has not come to them yet: writing now puts them in the same picture)
bool hd_read(uint32_t pass, int rows);
uint32_t hd_read_eta(int rows);              // when it will have (µs, the board's clock; by the last passes)
const uint16_t *hd_fb();                     // the frame buffer (what is on screen; DMA writes it — drop the cache first)
void hd_set_brightness(uint8_t level);       // between frames (the engine calls it)
void hd_set_power(bool on);                  // the light on / off — between frames too
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);  // the output queue — for sys
void hd_regs(char *out, int n);              // the fills and writes in a line — for sys

// ---------- Sleep and buttons (halo_guition_system.cpp, halo_guition_frame.cpp) ----------
void hp_frame_end();     // the engine, once the frame is on the screen: asked to sleep — "pretend" and watch the wake-ups
void hf_swallow_boot();  // the BOOT press that woke the board is not a press (halo_guition_frame.cpp)

// ---------- Touch (halo_guition_touch.cpp) ----------
bool ht_begin();
