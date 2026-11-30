// The GUITION ESP32-4848S040's touch: GT911 on the board's I2C bus (SDA 19, SCL 45), at 0x5D or — if the straps picked so —
// 0x14. No reset and no interrupt line reach the processor: the chip is asked by polling, reports come every ~10 ms while a
// finger is down (the P4 board's way, ports/p4_lcd7/halo_p4_touch.cpp).
//
// Status at 0x814E: bit 7 — a new report, bits 0-3 — how many fingers; 8 bytes a finger from 0x814F (track id, x, y, size);
// writing 0 to 0x814E takes the report. The axes are the panel's own.
//
// The board has no power chip and no battery: it runs from USB. halo_battery says so, halo_pwr_event has nothing to tell
// (there is no PWR button, and BOOT can't be read either: GPIO0 is the panel's R4 — halo_guition.h).
#include <sdkconfig.h>
#if defined(HALO_BOARD_GUITION4848)  // this board's port: other boards build their own
#include "halo_guition.h"

#include <driver/i2c_master.h>

#define REPORT_AFTER_US 8000  // nothing to ask for this long after a report
#define RELEASE_US 100000     // no reports for this long: the finger is gone even without a "no fingers" report

static i2c_master_dev_handle_t tp;

#define HIST 8
static HaloTouchSample hist[HIST];
static int hist_n, hist_head;
static portMUX_TYPE hist_mux = portMUX_INITIALIZER_UNLOCKED;

int halo_touch_samples(HaloTouchSample *out, int max) {
  portENTER_CRITICAL(&hist_mux);
  const int n = min(max, hist_n);
  for (int i = 0; i < n; i++) out[i] = hist[(hist_head - i + HIST) % HIST];
  portEXIT_CRITICAL(&hist_mux);
  return n;
}

// ---------- The power: none to ask — the board is on USB ----------
HaloBattery halo_battery() {
  return {true, false, true, false, -1, 0, 5000, 5000, 250};  // (no battery, USB in, no chip to read the voltages from)
}

uint8_t halo_pwr_event() {
  return 0;  // no PWR button on this board
}

// A palm over the screen: this touch chip can't tell (Halo.h: halo_touch_palm)
void halo_palm_listen(bool) {}
bool halo_touch_palm() {
  return false;
}
bool halo_palm_near() {
  return false;
}

// ---------- Touch ----------
static bool gt_read(uint16_t reg, uint8_t *out, size_t n) {
  const uint8_t r[2] = {(uint8_t)(reg >> 8), (uint8_t)reg};
  return i2c_master_transmit_receive(tp, r, 2, out, n, 20) == ESP_OK;
}

static bool gt_take() {  // the report is read: the chip may write the next one
  const uint8_t w[3] = {0x81, 0x4E, 0};
  return i2c_master_transmit(tp, w, 3, 20) == ESP_OK;
}

static int16_t down_x, down_y, last_x, last_y;
static uint16_t reports;

static void release(const char *why) {
  portENTER_CRITICAL(&hist_mux);
  hist_n = 0;
  portEXIT_CRITICAL(&hist_mux);
  if (reports) LOG("touch up %d,%d: moved %+d,%+d, %u reports (%s)\n", last_x, last_y, last_x - down_x, last_y - down_y, reports, why);
  reports = 0;
}

static void touch_task(void *) {
  int track = -1;      // the finger we follow: with two on the glass their order in the report changes
  uint32_t last = 0;   // when the latest report came
  uint32_t asked = 0;  // questions in a row without an answer
  for (;;) {
    if (hist_n) {
      const int32_t left = (int32_t)(REPORT_AFTER_US - (trace_now() - last));
      if (left >= 1000) vTaskDelay(left / 1000);
      if (asked >= 200) vTaskDelay(1);  // (40 ms of asking: a finger that stopped reporting, stay polite on the bus)
    } else {
      vTaskDelay(3);
    }
    if (!tp) {
      vTaskDelay(50);
      continue;
    }
    uint8_t st = 0;
    const uint32_t t = trace_now();
    if (!gt_read(0x814E, &st, 1)) {
      vTaskDelay(5);
      continue;
    }
    if (!(st & 0x80)) {
      asked++;
      if (hist_n && t - last > RELEASE_US) track = -1, release("timeout");
      continue;
    }
    asked = 0;
    const int n = st & 0x0F;
    if (n < 1 || n > 5) {
      gt_take();
      track = -1;
      release("lift");
      continue;
    }
    uint8_t p[40];
    const bool ok = gt_read(0x814F, p, n * 8);
    gt_take();
    if (!ok) continue;
    int i = -1;
    if (track < 0) i = 0, track = p[0];
    else
      for (int k = 0; k < n; k++)
        if (p[k * 8] == track) i = k;
    if (i < 0) {  // the finger we followed is gone and another one stays: a new touch, not a jump to where that one is
      track = -1;
      release("finger changed");
      continue;
    }
    const int x = p[i * 8 + 1] | (p[i * 8 + 2] << 8), y = p[i * 8 + 3] | (p[i * 8 + 4] << 8);
    const HaloTouchSample s = {(int16_t)constrain(x, 0, HALO_W - 1), (int16_t)constrain(y, 0, HALO_H - 1), t};
    portENTER_CRITICAL(&hist_mux);
    hist_head = (hist_head + 1) % HIST;
    hist[hist_head] = s;
    if (hist_n < HIST) hist_n++;
    portEXIT_CRITICAL(&hist_mux);
    last = t;
    trace_mark(TR_TOUCH_READ, s.x, s.y);
    if (!reports++) down_x = s.x, down_y = s.y, LOG("touch down %d,%d\n", s.x, s.y);
    last_x = s.x, last_y = s.y;
  }
}

// ---------- I2C for the sketch (the same bus: the driver takes turns between tasks by itself) ----------
HaloI2c halo_i2c(uint8_t addr) {
  return hg_device(addr);
}

bool halo_i2c_write(HaloI2c d, uint8_t reg, uint8_t val) {
  const uint8_t w[2] = {reg, val};
  return d && i2c_master_transmit(d, w, 2, 20) == ESP_OK;
}

bool halo_i2c_read(HaloI2c d, uint8_t reg, uint8_t *buf, int n) {
  return d && i2c_master_transmit_receive(d, &reg, 1, buf, n, 20) == ESP_OK;
}

bool ht_begin() {
  if (!hg_bus()) return false;
  // No reset line: the chip answers at the address its straps picked when the board powered up
  tp = hg_device(0x5D);
  if (!tp) tp = hg_device(0x14);
  halo_command("battery", [](const char *) {
    const HaloBattery b = halo_battery();
    LOG("battery: %s, usb %s; this board has no power chip\n", b.present ? "present" : "none", b.usb ? "yes" : "no");
  });
  halo_command("pwr", [](const char *) { LOG("pwr: there is no PWR button on this board\n"); });
  xTaskCreatePinnedToCore(touch_task, "halo_touch", 4096, nullptr, 12, nullptr, 0);  // (LOG takes most of it)
  LOG("touch: GT911 %s\n", tp ? "ok" : "NOT FOUND");
  return tp != nullptr;
}

#endif  // HALO_BOARD_GUITION4848
