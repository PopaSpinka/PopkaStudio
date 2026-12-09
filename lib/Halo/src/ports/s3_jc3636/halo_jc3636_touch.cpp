// JC3636W518: CST816S touch controller on I2C0 (SDA 7, SCL 8, addr 0x15), reset on GPIO40, INT on GPIO41.
//
// Touch data starts at register 0x01: gesture, finger count, 12-bit X and Y (4 MSBs in the low nibble of the first
// byte). Single-touch controller: either a finger is down or it is not.
//
// Polled every 3 ms instead of interrupt-driven: CST816S auto-sleeps when idle and polling guarantees immediate
// release detection when finger count drops to 0.
//
// No battery/PMIC on this board (USB-powered): halo_battery() and halo_pwr_event() report accordingly.
#include <sdkconfig.h>
#if defined(HALO_BOARD_JC3636)  // this board's port: other boards build their own
#include "halo_jc3636.h"

#include <driver/gpio.h>
#include <driver/i2c_master.h>

#include <algorithm>

#define RELEASE_US 80000  // timeout without I2C response treated as finger release
// Minimum interval between history samples. We poll every 3 ms to catch lift-off immediately, but Halo's velocity
// estimator uses the last 8 samples in a 60 ms window assuming ~100 Hz reports (halo_ui.cpp). Decimating history to
// 10 ms spans 80 ms across 8 samples so fast flings are not lost to end-of-stroke deceleration.
#define HIST_EVERY_US 10000

static i2c_master_bus_handle_t bus_;
static i2c_master_dev_handle_t tp_;
static SemaphoreHandle_t bus_mux_;
static volatile bool kick_;
static volatile bool dot_;  // calibration mode: draw a dot under the finger

#define HIST 8
static HaloTouchSample hist[HIST];
static int hist_n, hist_head;
static portMUX_TYPE hist_mux = portMUX_INITIALIZER_UNLOCKED;

int halo_touch_samples(HaloTouchSample *out, int max) {
  portENTER_CRITICAL(&hist_mux);
  const int n = std::min(max, hist_n);
  for (int i = 0; i < n; i++) out[i] = hist[(hist_head - i + HIST) % HIST];
  portEXIT_CRITICAL(&hist_mux);
  return n;
}

// ---------- I2C bus ----------
void ht_bus_lock() {
  if (bus_mux_) xSemaphoreTake(bus_mux_, portMAX_DELAY);
}
void ht_bus_unlock() {
  if (bus_mux_) xSemaphoreGive(bus_mux_);
}

i2c_master_dev_t *ht_i2c_device(uint8_t addr) {
  if (!bus_) return nullptr;
  ht_bus_lock();
  const esp_err_t probe = i2c_master_probe(bus_, addr, 50);
  ht_bus_unlock();
  if (probe != ESP_OK) return nullptr;
  i2c_device_config_t cfg = {};
  cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  cfg.device_address = addr;
  cfg.scl_speed_hz = 400000;
  i2c_master_dev_handle_t d = nullptr;
  if (i2c_master_bus_add_device(bus_, &cfg, &d) != ESP_OK) return nullptr;
  return d;
}

void ht_kick() {
  kick_ = true;
}

// ---------- Power: USB-only board ----------
HaloBattery halo_battery() {
  return {true, false, true, false, -1, 0, 5000, 5000, 250};
}

uint8_t halo_pwr_event() {
  return 0;  // no PWR button on this board
}

// CST816S does not support palm detection (Halo.h: halo_touch_palm)
void halo_palm_listen(bool) {}
bool halo_touch_palm() {
  return false;
}
bool halo_palm_near() {
  return false;
}

// halo_touch_on / halo_touch_is_on / halo_finger_blocked live in ../halo_ui.cpp; port only queries halo_touch_is_on().

// ---------- Touch polling ----------
static bool cst_read(uint8_t reg, uint8_t *out, size_t n) {
  ht_bus_lock();
  const bool ok = i2c_master_transmit_receive(tp_, &reg, 1, out, n, 20) == ESP_OK;
  ht_bus_unlock();
  return ok;
}

static uint32_t hist_at;  // timestamp of last sample pushed to history
static int16_t down_x, down_y, last_x, last_y;
static uint16_t reports;

static void release(const char *why) {
  portENTER_CRITICAL(&hist_mux);
  hist_n = 0;
  portEXIT_CRITICAL(&hist_mux);
  if (reports)
    LOG("touch up %d,%d: moved %+d,%+d, %u reports (%s)\n", last_x, last_y, last_x - down_x, last_y - down_y, reports,
        why);
  reports = 0;
}

static void touch_task(void *) {
  uint32_t last = 0;
  for (;;) {
    if (!kick_) vTaskDelay(max<TickType_t>(1, pdMS_TO_TICKS(3)));
    kick_ = false;
    if (!tp_ || !halo_touch_is_on()) {
      if (hist_n) release("touch off");
      vTaskDelay(pdMS_TO_TICKS(halo_touch_is_on() ? 50 : 20));
      continue;
    }
    // 0x01: gesture, 0x02: finger count, 0x03..0x06: X and Y big-endian (4 MSB bits in high byte)
    uint8_t p[6];
    const uint32_t t = trace_now();
    if (!cst_read(0x01, p, sizeof(p))) {
      if (hist_n && t - last > RELEASE_US) release("timeout");
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    const int fingers = p[1] & 0x0F;
    if (fingers < 1) {
      // Release immediately when the controller reports 0 fingers so fast flings don't lose velocity while waiting.
      if (hist_n) release("lift");
      continue;
    }
    const int x = ((p[2] & 0x0F) << 8) | p[3];
    const int y = ((p[4] & 0x0F) << 8) | p[5];
    if (x >= HALO_W || y >= HALO_H) continue;  // discard uninitialized coordinates
    // Inverse transform from physical touch coordinates into rotated display coordinates.
    int cx_ = x, cy_ = y;
    switch (hd_rotation()) {
      case 1: cx_ = y, cy_ = HALO_W - 1 - x; break;
      case 2: cx_ = HALO_W - 1 - x, cy_ = HALO_H - 1 - y; break;
      case 3: cx_ = HALO_H - 1 - y, cy_ = x; break;
      default: break;
    }
    const HaloTouchSample s = {(int16_t)cx_, (int16_t)cy_, t};
    last = t;
    last_x = s.x, last_y = s.y;
    if (hist_n && (uint32_t)(t - hist_at) < HIST_EVERY_US) continue;
    hist_at = t;
    portENTER_CRITICAL(&hist_mux);
    hist_head = (hist_head + 1) % HIST;
    hist[hist_head] = s;
    if (hist_n < HIST) hist_n++;
    portEXIT_CRITICAL(&hist_mux);
    trace_mark(TR_TOUCH_READ, s.x, s.y);
    if (dot_) hd_dot(s.x, s.y);
    if (!reports++) down_x = s.x, down_y = s.y, LOG("touch down %d,%d\n", s.x, s.y);
  }
}

// ---------- Sketch I2C helpers (shared bus, serialized by bus_mux_) ----------
HaloI2c halo_i2c(uint8_t addr) {
  return ht_i2c_device(addr);
}

bool halo_i2c_write(HaloI2c d, uint8_t reg, uint8_t val) {
  if (!d) return false;
  const uint8_t w[2] = {reg, val};
  ht_bus_lock();
  const bool ok = i2c_master_transmit(d, w, 2, 20) == ESP_OK;
  ht_bus_unlock();
  return ok;
}

bool halo_i2c_read(HaloI2c d, uint8_t reg, uint8_t *buf, int n) {
  if (!d) return false;
  ht_bus_lock();
  const bool ok = i2c_master_transmit_receive(d, &reg, 1, buf, n, 20) == ESP_OK;
  ht_bus_unlock();
  return ok;
}

bool ht_begin() {
  bus_mux_ = xSemaphoreCreateMutex();

  i2c_master_bus_config_t bcfg = {};
  bcfg.i2c_port = I2C_NUM_0;
  bcfg.sda_io_num = (gpio_num_t)HALO_PIN_SDA;
  bcfg.scl_io_num = (gpio_num_t)HALO_PIN_SCL;
  bcfg.clk_source = I2C_CLK_SRC_DEFAULT;
  bcfg.glitch_ignore_cnt = 7;
  bcfg.flags.enable_internal_pullup = true;
  if (i2c_new_master_bus(&bcfg, &bus_) != ESP_OK) {
    LOG("touch: I2C bus did not start\n");
    return false;
  }

  // Hardware reset CST816S and wait for it to respond on I2C.
  gpio_config_t rst = {};
  rst.pin_bit_mask = 1ULL << HALO_PIN_TP_RST;
  rst.mode = GPIO_MODE_OUTPUT;
  gpio_config(&rst);
  gpio_set_level((gpio_num_t)HALO_PIN_TP_RST, 0);
  vTaskDelay(pdMS_TO_TICKS(10));
  gpio_set_level((gpio_num_t)HALO_PIN_TP_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(50));

  tp_ = ht_i2c_device(HALO_TOUCH_ADDR);
  if (tp_) {
    // Disable CST816S auto-sleep (reg 0xFE = 0xFF) so report rate stays responsive for fast swipes.
    const uint8_t off[2] = {0xFE, 0xFF};
    ht_bus_lock();
    const bool ok = i2c_master_transmit(tp_, off, 2, 20) == ESP_OK;
    ht_bus_unlock();
    LOG("touch: auto-sleep %s\n", ok ? "disabled" : "disable failed");
  }

  halo_command("battery", [](const char *) {
    LOG("battery: none, usb yes; this board has no power chip\n");
  });
  halo_command("pwr", [](const char *) { LOG("pwr: there is no PWR button on this board\n"); });
  halo_command("touchdot", [](const char *a) {
    dot_ = !(a && *a == '0');
    LOG("touchdot: %s\n", dot_ ? "on" : "off");
  });
  hp_rotate_commands();
  xTaskCreatePinnedToCore(touch_task, "halo_touch", 4096, nullptr, 12, nullptr, 0);
  LOG("touch: CST816S %s\n", tp_ ? "ok" : "NOT FOUND");
  return tp_ != nullptr;
}

#endif  // HALO_BOARD_JC3636
