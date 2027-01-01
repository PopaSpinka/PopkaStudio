// ESP32-C6-Touch-AMOLED-2.06: the shared I2C bus and screen-only sleep.
// No CPU sleep, PMU rail changes or charger tuning in this experimental port.
#include <sdkconfig.h>
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <freertos/semphr.h>

namespace {
constexpr int PIN_SDA = 8, PIN_SCL = 7, PIN_BOOT = 9, PIN_TP_INT = 15, PIN_TP_RST = 10;
constexpr int BUS_TIMEOUT = 20;
static i2c_master_bus_handle_t bus;
static HaloI2c devices[128];
static StaticSemaphore_t bus_mutex_storage;
static SemaphoreHandle_t bus_mutex;
static portMUX_TYPE state_mux = portMUX_INITIALIZER_UNLOCKED;

// Created once in hs_begin, before tasks may use the public bus. All probes,
// handle creation and transfers share this mutex, with bounded waits.
struct BusLock {
  bool held;
  BusLock() : held(bus_mutex && xSemaphoreTake(bus_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {}
  ~BusLock() { if (held) xSemaphoreGive(bus_mutex); }
};
static bool known_device(HaloI2c d) {
  if (!d) return false;
  for (int i = 1; i < 127; ++i) if (devices[i] == d) return true;
  return false;
}

static HaloI2c touch_dev, pmu;
static HaloTouchSample history[8];
static int hist_n, hist_head;
static bool touch_down, touch_swallow, touch_ft;
static volatile bool touch_edge;
static uint32_t touch_downs, last_touch_ms;
static volatile uint32_t touch_irq_us;
static HaloBattery battery = {false, false, false, false, -1, 0, 0, 0, 0};
static uint8_t pwr_events;
static TaskHandle_t peripheral_task;
static bool boot_down, boot_long_done = true, boot_swallow;
static uint32_t boot_down_ms;
static bool boot_cmd, boot_long_cmd;
static volatile bool sleep_req, wake_req;
static volatile uint32_t sleep_req_ms;
static bool asleep, boot_armed;
static uint32_t sleep_ms, sleep_downs;
static int64_t asleep_at_us;
static uint8_t woke;

static void IRAM_ATTR touch_irq() {
  touch_irq_us = (uint32_t)esp_timer_get_time();
  touch_edge = true;
}

static void touch_release() {
  portENTER_CRITICAL(&state_mux);
  touch_down = false, touch_swallow = false, hist_n = 0;
  portEXIT_CRITICAL(&state_mux);
}

static void touch_poll() {
  if (!touch_dev) return;
  if (touch_ft) {
    // FT6146 reports a new contact after its falling edge; once held down,
    // keep reading so that the lift is never lost if the edge is missed.
    portENTER_CRITICAL(&state_mux);
    const bool read_now = touch_edge || touch_down;
    if (read_now) touch_edge = false;
    portEXIT_CRITICAL(&state_mux);
    if (!read_now) return;
  }
  uint8_t r[5] = {};
  const uint32_t now = millis();
  if (!halo_i2c_read(touch_dev, 0x02, r, sizeof r)) {
    // A lost lift / unplugged controller must not leave a finger stuck down.
    if (touch_ft) touch_edge = true;
    if (now - last_touch_ms >= 100) touch_release();
    return;
  }
  const int contacts = r[0] & 15, event = r[1] >> 6;
  if (!contacts || contacts > 2 || event == 1 || event == 3) {
    touch_release();
    return;
  }
  const int px = (r[1] & 15) << 8 | r[2], py = (r[3] & 15) << 8 | r[4];
  if (px >= 410 || py >= 502) {
    touch_release();
    return;
  }
  last_touch_ms = now;
#if defined(HALO_LANDSCAPE) && defined(HALO_FLIP)
  const int x = 501 - py, y = px;
#elif defined(HALO_LANDSCAPE)
  const int x = py, y = 409 - px;
#elif defined(HALO_FLIP)
  const int x = 409 - px, y = 501 - py;
#else
  const int x = px, y = py;
#endif
  const uint32_t us = (uint32_t)esp_timer_get_time(), irq = touch_irq_us;
  const HaloTouchSample sample = {(int16_t)x, (int16_t)y, us - irq < 20000 ? irq : us};
  portENTER_CRITICAL(&state_mux);
  if (!touch_down) ++touch_downs;
  touch_down = true;
  hist_head = (hist_head + 1) % 8;
  history[hist_head] = sample;
  if (hist_n < 8) ++hist_n;
  portEXIT_CRITICAL(&state_mux);
}

static bool pmu_bits(uint8_t reg, uint8_t bits) {
  uint8_t value;
  return halo_i2c_read(pmu, reg, &value, 1) && halo_i2c_write(pmu, reg, value | bits);
}

static void power_poll() {
  static uint32_t pwr_at, batt_at;
  static bool batt_seen;
  if (!pmu) return;
  const uint32_t now = millis();
  if (now - pwr_at >= 100) {
    pwr_at = now;
    uint8_t flags;
    if (halo_i2c_read(pmu, 0x49, &flags, 1) && (flags &= 0x0C) &&
        halo_i2c_write(pmu, 0x49, flags)) {
      portENTER_CRITICAL(&state_mux);
      pwr_events |= (flags & 8 ? HALO_PWR_CLICK : 0) | (flags & 4 ? HALO_PWR_LONG : 0);
      portEXIT_CRITICAL(&state_mux);
    }
  }
  if (batt_seen && now - batt_at < 2000) return;
  batt_at = now, batt_seen = true;
  HaloBattery b = {};
  b.percent = -1;
  uint8_t st[2], adc[10], percent;
  if (halo_i2c_read(pmu, 0x00, st, 2) && halo_i2c_read(pmu, 0x34, adc, sizeof adc) &&
      halo_i2c_read(pmu, 0xA4, &percent, 1)) {
    b.ok = true, b.present = st[0] & 8, b.usb = (st[0] & 0x20) && !(st[1] & 8);
    b.charging = ((st[1] >> 5) & 3) == 1;
    b.percent = b.present && percent <= 100 ? (int8_t)percent : -1;
    auto word = [&](int i) { return (uint16_t)((adc[i] & 0x3F) << 8 | adc[i + 1]); };
    b.mv = b.present ? (uint16_t)((adc[0] & 0x1F) << 8 | adc[1]) : 0;
    b.vbus_mv = b.usb ? word(4) : 0;
    b.vsys_mv = word(6);
    b.temp10 = (int16_t)(220 + (7274 - (int)word(8)) / 2);
  }
  portENTER_CRITICAL(&state_mux);
  battery = b;  // A failed exchange is unavailable data, not a fabricated reading.
  portEXIT_CRITICAL(&state_mux);
}

static void peripherals(void *) {
  for (;;) {
    touch_poll();
    power_poll();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
}  // namespace

HaloI2c halo_i2c(uint8_t addr) {
  if (!bus || addr == 0 || addr >= 127) return nullptr;
  BusLock lock;
  if (!lock.held) return nullptr;
  if (devices[addr]) return devices[addr];
  if (i2c_master_probe(bus, addr, BUS_TIMEOUT) != ESP_OK) return nullptr;
  i2c_device_config_t config = {};
  config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  config.device_address = addr, config.scl_speed_hz = 400000;
  HaloI2c dev = nullptr;
  if (i2c_master_bus_add_device(bus, &config, &dev) != ESP_OK) return nullptr;
  return devices[addr] = dev;
}

bool halo_i2c_write(HaloI2c d, uint8_t reg, uint8_t val) {
  BusLock lock;
  if (!lock.held || !known_device(d)) return false;
  const uint8_t data[2] = {reg, val};
  return i2c_master_transmit(d, data, sizeof data, BUS_TIMEOUT) == ESP_OK;
}

bool halo_i2c_read(HaloI2c d, uint8_t reg, uint8_t *out, int n) {
  if (!out || n <= 0) return false;
  BusLock lock;
  if (!lock.held || !known_device(d)) return false;
  return i2c_master_transmit_receive(d, &reg, 1, out, n, BUS_TIMEOUT) == ESP_OK;
}

int halo_touch_samples(HaloTouchSample *out, int max) {
  if (!out || max <= 0) return 0;
  portENTER_CRITICAL(&state_mux);
  const int n = touch_swallow ? 0 : min(max, hist_n);
  for (int i = 0; i < n; ++i) out[i] = history[(hist_head - i + 8) % 8];
  portEXIT_CRITICAL(&state_mux);
  return n;
}

HaloBattery halo_battery() {
  portENTER_CRITICAL(&state_mux);
  const HaloBattery b = battery;
  portEXIT_CRITICAL(&state_mux);
  return b;
}

uint8_t halo_pwr_event() {
  portENTER_CRITICAL(&state_mux);
  const uint8_t event = pwr_events;
  pwr_events = 0;
  portEXIT_CRITICAL(&state_mux);
  return event;
}

// Neither panel revision has a validated palm/proximity report here.
void halo_palm_listen(bool) {}
bool halo_touch_palm() { return false; }
bool halo_palm_near() { return false; }

bool halo_boot_click() {
  static uint8_t hist = 0xFF;
  hist = (hist << 1) | (gpio_get_level((gpio_num_t)PIN_BOOT) ? 1 : 0);
  if (boot_cmd) return boot_cmd = false, true;
  if (boot_swallow)
    boot_swallow = false, boot_down = true, boot_down_ms = millis(), boot_long_done = false;
  if (!boot_down && (hist & 3) == 0)
    return boot_down_ms = millis(), boot_long_done = false, boot_down = true;
  if (boot_down && (hist & 3) == 3) boot_down = false, boot_long_done = true;
  return false;
}

bool halo_boot_long() {
  if (boot_long_cmd) return boot_long_cmd = false, true;
  if (boot_long_done || !boot_down || millis() - boot_down_ms < HALO_BOOT_LONG_MS) return false;
  return boot_long_done = true;
}

void hs_begin(bool touch) {
  static bool begun;
  if (begun) return;
  begun = true;
  pinMode(PIN_BOOT, INPUT_PULLUP);
  halo_command("boot", [](const char *a) { (strstr(a, "long") ? boot_long_cmd : boot_cmd) = true; });
  halo_command("pwr", [](const char *a) {
    portENTER_CRITICAL(&state_mux);
    pwr_events |= strstr(a, "long") ? HALO_PWR_LONG : HALO_PWR_CLICK;
    portEXIT_CRITICAL(&state_mux);
  });
  bus_mutex = xSemaphoreCreateMutexStatic(&bus_mutex_storage);
  i2c_master_bus_config_t config = {};
  config.i2c_port = I2C_NUM_0;
  config.sda_io_num = (gpio_num_t)PIN_SDA, config.scl_io_num = (gpio_num_t)PIN_SCL;
  config.clk_source = I2C_CLK_SRC_DEFAULT, config.glitch_ignore_cnt = 7;
  config.flags.enable_internal_pullup = true;
  if (!bus_mutex || i2c_new_master_bus(&config, &bus) != ESP_OK) {
    bus = nullptr;
    LOG("i2c: unavailable\n");
    return;
  }
  if (touch) {
    pinMode(PIN_TP_INT, INPUT_PULLUP);
    pinMode(PIN_TP_RST, OUTPUT);
    digitalWrite(PIN_TP_RST, LOW), delay(20);
    digitalWrite(PIN_TP_RST, HIGH), delay(120);
    // Waveshare revisions: reset first, CST820B before FT6146; no retry loop
    // holding display initialization hostage when the touch panel is absent.
    touch_dev = halo_i2c(0x15);
    if (touch_dev) {
      halo_i2c_write(touch_dev, 0xFA, 0x10);
      LOG("touch: CST820B (0x15)\n");
    } else if ((touch_dev = halo_i2c(0x38))) {
      touch_ft = true;
      halo_i2c_write(touch_dev, 0xA5, 0x01);  // monitor, not hibernate: a touch can wake it
      LOG("touch: FT6146 (0x38)\n");
    } else LOG("touch: not found\n");
    if (touch_dev) attachInterrupt(PIN_TP_INT, touch_irq, FALLING);
  }
  pmu = halo_i2c(0x34);
  if (pmu) {
    // Enable measurements, gauge and PWR flags only. In particular leave all
    // charger current/voltage registers and regulator settings untouched.
    pmu_bits(0x18, 0x08);
    pmu_bits(0x30, 0x1D);
    pmu_bits(0x41, 0x0C);
    power_poll();
  }
  if (xTaskCreate(peripherals, "c6-periph", 3072, nullptr, 2, &peripheral_task) != pdPASS) {
    peripheral_task = nullptr;
    LOG("peripherals: no task memory; polling once a frame\n");
  }
}

void halo_sleep(uint32_t ms) { sleep_req_ms = ms, sleep_req = true; }
uint8_t halo_woke() { return woke; }
void halo_wake() { wake_req = true; }
bool halo_asleep() { return asleep; }
void halo_sleep_on_usb(bool) {}
void halo_stay_awake(bool) {}
uint64_t halo_sleep_us() { return 0; }

void hp_frame_end() {
  if (!peripheral_task) touch_poll(), power_poll();
  hm_tick();
  woke = 0;
  if (wake_req) wake_req = sleep_req = asleep = false;
  if (sleep_req) {
    sleep_req = false;
    if (!asleep) {
      asleep_at_us = esp_timer_get_time(), boot_armed = false;
      portENTER_CRITICAL(&state_mux);
      sleep_downs = touch_downs;
      portEXIT_CRITICAL(&state_mux);
    }
    sleep_ms = sleep_req_ms, asleep = true;
  }
  if (!asleep) return;
  const bool pressed = !gpio_get_level((gpio_num_t)PIN_BOOT);
  if (!pressed) boot_armed = true;
  uint8_t reason = 0;
  portENTER_CRITICAL(&state_mux);
  // A complete quick tap counts too. Hide the waking finger until its lift.
  if (touch_downs != sleep_downs) reason = HALO_WAKE_TOUCH, touch_swallow = touch_down;
  portEXIT_CRITICAL(&state_mux);
  if (!reason && boot_armed && pressed) reason = HALO_WAKE_BOOT, boot_swallow = true;
  if (!reason && sleep_ms && (esp_timer_get_time() - asleep_at_us) / 1000 >= sleep_ms) reason = HALO_WAKE_TIMER;
  if (reason == HALO_WAKE_TOUCH) hu_swallow_touch();
  if (reason) asleep = false, woke = reason;
}

#endif  // HALO_BOARD_C6AMOLED206
