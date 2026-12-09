// The GUITION JC3636W518 board's own declarations: its pins and what its files share with each other.
//
// A 1.85" 360 x 360 round ST77916 panel on quad SPI, CST816S touch on I2C, and a PWM backlight.
// No power chip, no battery, no motion sensor, and no RTC: missing hardware features report false/unavailable.
//
// Pin assignments come from the vendor schematic (JC3636W518EN/6-Schematic diagram/, sheets 2_S3R8.pdf and 4_LCD.pdf):
// every signal stub on the MCU sheet has a matching GPIO label except LCD_TE, which is unwired.
#pragma once

#include "halo_internal.h"
#include "../esp32_common/halo_esp32.h"

// ---------- Board pins ----------
// Quad SPI display: four data lines, clock, chip select. Command word is 32 bits (0x02 single-line command,
// 0x32 quad-line pixel write), parameters are 8 bits.
#define HALO_PIN_SD0 11
#define HALO_PIN_SD1 12
#define HALO_PIN_SD2 13
#define HALO_PIN_SD3 14
#define HALO_PIN_SCLK 9
#define HALO_PIN_CS 10
#define HALO_PIN_RST 47
#define HALO_PIN_BL 15  // PWM backlight, active high (LEDC, 1220 Hz, 10-bit)
// Panel TE is not wired to any GPIO on this board; no HALO_PIN_TE is defined and frame pacing runs software-timed.
#define HALO_PIN_SDA 7
#define HALO_PIN_SCL 8
#define HALO_PIN_TP_RST 40
#define HALO_PIN_TP_INT 41
#define HALO_PIN_BOOT 0
#define HALO_TOUCH_ADDR 0x15  // CST816S
#define HALO_PANEL_X 0        // first visible column (no horizontal offset)

// ---------- Display (halo_jc3636_display.cpp) ----------
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();                        // free DMA buffer (waits if all are in flight)
void hd_buffer2(uint16_t **a, uint16_t **b);  // two sequential DMA buffers (sent via two ordered hd_send calls)
void hd_send(int x0, int y, int w, int rows);  // enqueue buffer handed out by hd_buffer (non-blocking)
void hd_wait_idle();                          // wait until all queued DMA transfers complete
// No hardware TE: software-paced 60 Hz frame slots; hd_te_period() returns 0 to disable lead/chase scheduling.
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);
void hd_te_snapshot(uint32_t *count, uint32_t *rise);
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();
void hd_set_rotation(int r);  // 0..3 MADCTL rotation (0 and 2 verified on hardware)
int hd_rotation();
void hd_calib();                      // direct calibration pattern (bypasses frame engine)
void hd_fill(uint16_t color);         // solid fill probe for checking panel RAM edge offsets
void hd_dot(int x, int y);            // direct dot probe for verifying touch-to-display mapping
void hd_set_gap(int gx, int gy);      // window RAM offset (adjustable live via `gap` command)
void hd_get_gap(int *gx, int *gy);
void hd_set_brightness(uint8_t level);  // PWM backlight level (0..100)
void hd_set_power(bool on);             // panel display on/off
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);  // queue counters for `sys`
void hd_regs(char *out, int n);                        // queue/timeout summary string for `sys`

// Touch I2C bus (halo_jc3636_touch.cpp): add another device at 400 kHz, returns nullptr if no response or bus absent.
struct i2c_master_dev_t;
i2c_master_dev_t *ht_i2c_device(uint8_t addr);
// Bus lock held by touch_task during I2C transactions.
void ht_bus_lock();
void ht_bus_unlock();
void ht_kick();  // request an immediate touch poll

// ---------- Sleep & commands (halo_jc3636_system.cpp, halo_jc3636_frame.cpp) ----------
void hp_rotate_commands();  // register rotate, gap, fill, calib serial commands
void hp_frame_end();        // called by frame engine after each frame to manage sleep/wake
void hf_swallow_boot();     // swallow the BOOT press that woke the device

// ---------- Touch (halo_jc3636_touch.cpp) ----------
bool ht_begin();
