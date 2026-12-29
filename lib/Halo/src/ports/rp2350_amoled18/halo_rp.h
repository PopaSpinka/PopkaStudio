// The RP2350 board's own declarations: its pins and what its files give each other. Other boards never see this file.
#pragma once

#include "halo_internal.h"

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>
#include <hardware/gpio.h>

// Pins (Waveshare's schematic RP2350-Touch-AMOLED-1.8, checked on the board)
#define HALO_PIN_RTC_INT 3    // PCF85063 INT (open drain)
#define HALO_PIN_PMU_IRQ 2    // AXP2101 IRQ (open drain, 10 k up): low — it has something to say (PWR pressed)
#define HALO_PIN_TP_INT 4
#define HALO_PIN_TP_RST 5
#define HALO_PIN_SDA 6        // I2C1: the touch, AXP2101, QMI8658, PCF85063, ES8311 — 2.2 k up
#define HALO_PIN_SCL 7
#define HALO_PIN_IMU_INT1 8   // QMI8658 INT1
#define HALO_PIN_CS 9
#define HALO_PIN_SCLK 10      // … and the panel's four data lines right after it: 11..14
#define HALO_PIN_SD0 11
#define HALO_PIN_RST 15
#define HALO_PIN_TE 16
#define HALO_PIN_LCD_PWR 17   // DSI_PWR_EN: the panel's power, high — on
#define HALO_PIN_PWR 18       // SYS_OUT: high while PWR is held (a transistor; 10 k up behind it)
#define HALO_PIN_PA 19        // the speaker's amplifier, high — on
#define HALO_PIN_DOUT 20      // I2S → ES8311 DSDIN
#define HALO_PIN_DIN 21       // I2S ← ES8311 ASDOUT (its ADC: the one microphone)
#define HALO_PIN_MCLK 22
#define HALO_PIN_LRCK 23      // … BCLK right after it: 24
#define HALO_PIN_BCLK 24
#define HALO_PIN_SD_CS 25     // the microSD's slot (SPI1: SCK 26, MOSI 27, MISO 28): not used yet — its CS is held high
#define HALO_TOUCH_ADDR 0x15
#define HALO_PANEL_X 16       // the panel's first column

#define HALO_RP_APP_MAX 0xC00000  // the program's room: up to the player's tracks (esp/esp_partition.h; the passport's "app_max")

// ---------- Core (halo_rp_core.cpp) ----------
void hc_begin(const char *name);
void hc_loop();
void hc_stage(int s);  // the start's step: 0 core, 1 display bus, 2 panel, 3 dma, 4 touch, 5 tasks, 6 first frame, 7 running
bool hc_safe_mode();   // crashed twice in a row: the start without the screen
void hc_boot_done();
bool hc_serial_all(const uint8_t *p, size_t n);  // n bytes to the port; false — nobody reads it
void hc_alive();       // the frame task goes on: the watchdog waits (it is fed only while frames and loop both do)
void hc_flash_clock();  // the flash read at its full speed: at the start, after each write to it, after a sleep
void hc_watchdog(bool on);  // off for the sleep, on again after it

// ---------- Display (halo_rp_display.cpp) ----------
bool hd_begin(int buffers, uint8_t brightness);
uint16_t *hd_buffer();                         // a free buffer (waits while all are in the queue)
void hd_send(int x0, int y, int w, int rows);  // the buffer hd_buffer gave — into the queue (does not wait)
void hd_wait_idle();                           // all of it on the panel
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);
void hd_te_snapshot(uint32_t *count, uint32_t *rise);
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();
uint32_t hd_bus_hz();                          // the QSPI clock
void hd_clock();                               // the CPU's clock has changed (or is back after a sleep): the bus's divider
void hd_set_brightness(uint8_t level);         // between frames
void hd_set_power(bool on);                    // between frames
void hd_raw_cmd(uint8_t cmd, int data);        // (debug: lcdcmd)
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);

// ---------- Touch, I2C, the power chip (halo_rp_touch.cpp) ----------
bool ht_begin();
void ht_bus_lock();
void ht_bus_unlock();
uint32_t ht_touch_downs();
void ht_doze();            // the touch chip into its standby: only while the board sleeps (the bus is the caller's)
void ht_undoze();          // … and out of it
void ht_kick();            // read a report now (its interrupt was off: the sleep)
bool ht_usb_now();         // USB power now, the power chip read anew
bool ht_pwr_flags();       // the power chip's PWR flags read now (after a sleep); true — a press
void ht_i2c_clock();       // the I2C's divider again, after the clocks were changed

// ---------- Clock chip (halo_rp_rtc.cpp) ----------
void hr_begin();
void hr_tick();
int64_t hr_read_us();      // the chip's time, µs since 1970 (whole seconds); 0 — it has none
void hr_resync();          // after a sleep: the system clock against the chip's

// ---------- Sleep, motion, buttons (halo_rp_power.cpp, halo_rp_frame.cpp) ----------
void hp_begin();
void hp_loop();
void hp_frame_end();       // the frame is on the panel: asleep, if asked
void hf_swallow_boot();
bool hp_boot_down();       // BOOT held now (as last read)
void hp_boot_poll();       // reads it: a few µs with the flash off — once in a few frames

// ---------- Sound (halo_rp_audio.cpp) ----------
void ha_begin();
void ha_clock();           // the I2S's dividers again, after the clocks were changed
bool ha_busy();            // its bus runs now
