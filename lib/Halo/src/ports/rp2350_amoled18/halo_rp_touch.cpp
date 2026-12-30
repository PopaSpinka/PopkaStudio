// The RP2350 board's I2C bus and what is read from it all the time: the touch, the PWR button, the battery.
//
// The touch — a Hynitron CST820 (I2C 0x15, INT GPIO4, reset GPIO5), as on the ESP32-S3 1.8 V2: its INT pulses while a
// finger is down and on a change; the interrupt notes the time and wakes the task (core 0), which reads the registers
// 0x01..0x06: [gesture] [fingers] [event << 6 | x >> 8] [x] [id << 4 | y >> 8] [y], event 1 — up. While a finger is
// down and no pulse came for 25 ms they are read anyway: a lift is never missed.
//
// The power chip — an AXP2101 (0x34). Its IRQ line (GPIO2, open drain) goes low when it has something to say: a short
// PWR press (register 0x49, bit 3 — after it is let go) or a long one (bit 2 — ~1.5 s, still held); so it is asked only
// then. Every 2 s — the battery: is there one, USB, charging, the percent, the voltages, its temperature (the registers
// as in ports/s3_amoled175/halo_touch.cpp).
//
// The bus — I2C1 at 400 kHz, by the SDK's plain calls: a transfer is 0.1–0.4 ms of the asking task's time. One mutex for
// all of it: the touch task, the sound's codec, the motion sensor, the clock chip, the sleep.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <hardware/i2c.h>
#include <hardware/irq.h>

#define I2C_HZ 400000
// How long a call may take: only a bus that hangs is meant. The SDK looks at the time before it looks whether the byte has gone,
// so a task that a frame has put aside in the middle of a transfer (the loop's: up to ~20 ms) comes back "timed out" — with
// 0.6 ms here the clock chip was now and then not written
#define I2C_WAIT_US 100000
static SemaphoreHandle_t bus_mx;

void ht_bus_lock() {
  if (bus_mx) xSemaphoreTake(bus_mx, portMAX_DELAY);
}
void ht_bus_unlock() {
  if (bus_mx) xSemaphoreGive(bus_mx);
}
void ht_i2c_clock() {
  i2c_set_baudrate(i2c1, I2C_HZ);
}

static bool wr(uint8_t addr, const uint8_t *b, int n, bool hold = false) {
  return i2c_write_timeout_us(i2c1, addr, b, n, hold, I2C_WAIT_US) == n;
}
static bool rd(uint8_t addr, uint8_t reg, uint8_t *b, int n) {
  return wr(addr, &reg, 1, true) && i2c_read_timeout_us(i2c1, addr, b, n, false, I2C_WAIT_US) == n;
}
static bool rd_locked(uint8_t addr, uint8_t reg, uint8_t *b, int n) {
  ht_bus_lock();
  const bool ok = rd(addr, reg, b, n);
  ht_bus_unlock();
  return ok;
}

// A device for the rest (Halo.h): its address is all there is to it
HaloI2c halo_i2c(uint8_t addr) {
  uint8_t b;
  if (!bus_mx) return nullptr;
  ht_bus_lock();
  const bool there = i2c_read_timeout_us(i2c1, addr, &b, 1, false, I2C_WAIT_US) == 1;  // (not there: it says no at once)
  ht_bus_unlock();
  return there ? (HaloI2c)(uintptr_t)addr : nullptr;
}
bool halo_i2c_write(HaloI2c d, uint8_t reg, uint8_t val) {
  const uint8_t w[2] = {reg, val};
  if (!d) return false;
  ht_bus_lock();
  const bool ok = wr((uint8_t)(uintptr_t)d, w, 2);
  ht_bus_unlock();
  return ok;
}
bool halo_i2c_read(HaloI2c d, uint8_t reg, uint8_t *buf, int n) {
  return d && rd_locked((uint8_t)(uintptr_t)d, reg, buf, n);
}

// ---------- The power chip ----------
#define PMU 0x34
static bool pmu;
static volatile uint8_t pwr_ev;  // HALO_PWR_* since the last halo_pwr_event()
static HaloBattery batt;
static uint32_t batt_at;
static portMUX_TYPE batt_mux = portMUX_INITIALIZER_UNLOCKED;

static uint8_t pmu_reg(uint8_t r) {
  uint8_t v = 0;
  rd(PMU, r, &v, 1);
  return v;
}
static void pmu_put(uint8_t r, uint8_t v) {
  const uint8_t w[2] = {r, v};
  wr(PMU, w, 2);
}
static uint16_t pmu_adc(uint8_t hi) {
  uint8_t b[2] = {0, 0};
  rd(PMU, hi, b, 2);
  return (uint16_t)((b[0] & 0x3F) << 8 | b[1]);
}

static bool usb_of(const uint8_t *st) {  // its status: USB is good, and it is the one that feeds the board
  return (st[0] & 0x20) && !(st[1] & 0x08);
}

static void battery_read() {  // (the bus is ours)
  uint8_t st[2];
  if (!pmu || !rd(PMU, 0x00, st, 2)) return;
  HaloBattery b = {};
  b.ok = true, b.present = st[0] & 0x08, b.usb = usb_of(st), b.charging = (st[1] >> 5) == 1;
  b.percent = b.present ? (int8_t)min(100, (int)pmu_reg(0xA4)) : -1;
  b.mv = b.present ? (uint16_t)((pmu_reg(0x34) & 0x1F) << 8 | pmu_reg(0x35)) : 0;
  b.vbus_mv = b.usb ? pmu_adc(0x38) : 0;
  b.vsys_mv = pmu_adc(0x3A);
  b.temp10 = (int16_t)(220 + (7274 - (int)pmu_adc(0x3C)) / 2);  // (22 + (7274 − x) / 20) · 10
  portENTER_CRITICAL(&batt_mux);
  batt = b;
  portEXIT_CRITICAL(&batt_mux);
}

HaloBattery halo_battery() {
  portENTER_CRITICAL(&batt_mux);
  const HaloBattery b = batt;
  portEXIT_CRITICAL(&batt_mux);
  return b;
}
bool ht_usb_now() {
  ht_bus_lock();
  battery_read();
  ht_bus_unlock();
  batt_at = millis();
  return halo_battery().usb;
}

static bool pwr_read() {  // (the bus is ours) its flags — taken and cleared
  uint8_t st[3];
  if (!pmu || !rd(PMU, 0x48, st, 3)) return false;
  for (int i = 0; i < 3; i++)
    if (st[i]) pmu_put(0x48 + i, st[i]);  // (all of them: any one left holds the line low)
  if (st[1] & 0xC0) batt_at = millis() - 2000;  // (the cable: the battery's state read anew at once)
  const uint8_t ev = (st[1] & 0x08 ? HALO_PWR_CLICK : 0) | (st[1] & 0x04 ? HALO_PWR_LONG : 0);
  if (!ev) return false;
  __atomic_fetch_or(&pwr_ev, ev, __ATOMIC_RELAXED);
  LOG("pwr:%s%s\n", ev & HALO_PWR_CLICK ? " click" : "", ev & HALO_PWR_LONG ? " long" : "");
  return true;
}
bool ht_pwr_flags() {
  ht_bus_lock();
  const bool any = pwr_read();
  ht_bus_unlock();
  return any;
}
uint8_t halo_pwr_event() {
  return __atomic_exchange_n(&pwr_ev, 0, __ATOMIC_RELAXED);
}

// ---------- The touch ----------
static TaskHandle_t task;
static volatile uint32_t irq_us, tp_downs;
#define HIST 8
static HaloTouchSample hist[HIST];
static volatile int hist_n;
static int hist_head;
static portMUX_TYPE hist_mux = portMUX_INITIALIZER_UNLOCKED;

int halo_touch_samples(HaloTouchSample *out, int max) {
  portENTER_CRITICAL(&hist_mux);
  const int n = min(max, (int)hist_n);
  for (int i = 0; i < n; i++) out[i] = hist[(hist_head - i + HIST) % HIST];
  portEXIT_CRITICAL(&hist_mux);
  return n;
}
uint32_t ht_touch_downs() {
  return tp_downs;
}

static void __not_in_flash_func(tp_isr)() {
  const uint32_t ev = gpio_get_irq_event_mask(HALO_PIN_TP_INT);
  if (!ev) return;
  gpio_acknowledge_irq(HALO_PIN_TP_INT, ev);
  irq_us = trace_now();
  if (halo_trace_on) halo_trace_put(TR_TOUCH, irq_us, 0, 0);
  if (!task) return;
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(task, &woken);
  portYIELD_FROM_ISR(woken);
}

static int16_t down_x, down_y, last_x, last_y;
static uint16_t reports;
static void release(const char *why) {
  portENTER_CRITICAL(&hist_mux);
  hist_n = 0;
  portEXIT_CRITICAL(&hist_mux);
  if (reports)
    LOG("touch up %d,%d: moved %+d,%+d, %u reports (%s)\n", last_x, last_y, last_x - down_x, last_y - down_y, reports, why);
  reports = 0;
}

// Asleep: the chip scans for a finger at its full speed for as long as it is let — 1.7 mA of the sleeping board's 5.6 (a
// meter in the cable). Its own standby (0xFE = 0: after 2 s with no finger) looks for one slowly and still pulls INT; it does
// not answer on the bus then, so awake it is not used: a touch brings it back by itself, else a reset does
static volatile bool dozing, revive;
void ht_doze() {  // (the bus is ours)
  if (dozing) return;
  static const uint8_t after[2] = {0xF9, 2}, on[2] = {0xFE, 0};
  dozing = wr(HALO_TOUCH_ADDR, after, 2) && wr(HALO_TOUCH_ADDR, on, 2);
}
void ht_undoze() {  // (up for good, not for a minute's digits)
  if (dozing) dozing = false, revive = true;
}

static void touch_task(void *) {
  int16_t raw_x = -1, raw_y = -1;
  for (;;) {
    if (revive && !hist_n) {
      static const uint8_t off[2] = {0xFE, 1};
      ht_bus_lock();
      const bool heard = wr(HALO_TOUCH_ADDR, off, 2);
      ht_bus_unlock();
      revive = false;
      if (!heard) {
        gpio_put(HALO_PIN_TP_RST, 0);
        vTaskDelay(pdMS_TO_TICKS(2));
        gpio_put(HALO_PIN_TP_RST, 1);
        vTaskDelay(pdMS_TO_TICKS(50));
      }
    }
    if (!gpio_get(HALO_PIN_PMU_IRQ)) ht_pwr_flags();
    if (!batt.ok || millis() - batt_at >= 2000) ht_usb_now();
    const bool pulse = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(hist_n ? 25 : 60));
    if (!pulse && !hist_n) continue;
    const uint32_t t = pulse ? irq_us : trace_now();
    uint8_t raw[6];
    bool ok = rd_locked(HALO_TOUCH_ADDR, 0x01, raw, sizeof(raw));
    if (!ok && pulse) vTaskDelay(pdMS_TO_TICKS(3)), ok = rd_locked(HALO_TOUCH_ADDR, 0x01, raw, sizeof(raw));  // (just awake)
    if (!ok) continue;
    const uint8_t *b = raw + 1;
    if (!(b[0] & 0x0F) || (b[1] >> 6) == 1) {
      release(pulse ? "lift" : "lift, read");
      continue;
    }
    const int px = (b[1] & 0x0F) << 8 | b[2], py = (b[3] & 0x0F) << 8 | b[4];
    if (!pulse && hist_n && px == raw_x && py == raw_y) continue;  // (between pulses: the same report again)
    raw_x = px, raw_y = py;
    const HaloTouchSample s = {(int16_t)constrain(px, 0, HALO_W - 1), (int16_t)constrain(py, 0, HALO_H - 1), t};
    portENTER_CRITICAL(&hist_mux);
    hist_head = (hist_head + 1) % HIST;
    hist[hist_head] = s;
    if (hist_n < HIST) hist_n = hist_n + 1;
    portEXIT_CRITICAL(&hist_mux);
    trace_mark(TR_TOUCH_READ, s.x, s.y);
    if (!reports++) down_x = s.x, down_y = s.y, tp_downs = tp_downs + 1, LOG("touch down %d,%d\n", s.x, s.y);
    last_x = s.x, last_y = s.y;
  }
}

void ht_kick() {
  if (task) irq_us = trace_now(), xTaskNotifyGive(task);
}

// (this chip tells no palm)
void halo_palm_listen(bool) {}
bool halo_touch_palm() {
  return false;
}
bool halo_palm_near() {
  return false;
}

bool ht_begin() {
  bus_mx = xSemaphoreCreateMutex();
  i2c_init(i2c1, I2C_HZ);
  gpio_set_function(HALO_PIN_SDA, GPIO_FUNC_I2C), gpio_set_function(HALO_PIN_SCL, GPIO_FUNC_I2C);
  gpio_pull_up(HALO_PIN_SDA), gpio_pull_up(HALO_PIN_SCL);
  gpio_init(HALO_PIN_TP_RST);
  gpio_put(HALO_PIN_TP_RST, 0);
  gpio_set_dir(HALO_PIN_TP_RST, GPIO_OUT);
  delay(20);
  gpio_put(HALO_PIN_TP_RST, 1);
  delay(60);
  for (int p : {HALO_PIN_TP_INT, HALO_PIN_PMU_IRQ, HALO_PIN_RTC_INT}) gpio_init(p), gpio_pull_up(p);
  gpio_init(HALO_PIN_PWR);

  uint8_t id = 0, mode = 0, en = 0;
  const bool found = rd_locked(HALO_TOUCH_ADDR, 0xA7, &id, 1);
  rd_locked(HALO_TOUCH_ADDR, 0xFA, &mode, 1);
  ht_bus_lock();
  pmu = rd(PMU, 0x41, &en, 1);
  if (pmu) {
    // ALDO1, 3.3 V — A3V3 of the schematic: the codec's analog side and the microphone. Off, the player plays and nothing is
    // heard; the chip keeps it as the firmware before left it, so it is not taken for granted
    pmu_put(0x92, (pmu_reg(0x92) & 0xE0) | 0x1C), pmu_put(0x90, pmu_reg(0x90) | 0x01);
    pmu_put(0x40, 0), pmu_put(0x41, 0xCC), pmu_put(0x42, 0);  // its interrupts: a cable in or out, PWR's short and long press
    pwr_read();                                                // (old flags away: the line up)
    pmu_put(0x30, pmu_reg(0x30) | 0x1D);  // its ADC: the battery, USB, the system, its temperature
    pmu_put(0x68, pmu_reg(0x68) | 0x01), pmu_put(0x18, pmu_reg(0x18) | 0x08);  // looks for a battery, counts its percent
    pwr_ev = 0;
  }
  ht_bus_unlock();
  halo_command("battery", [](const char *) {
    const HaloBattery b = halo_battery();
    LOG("battery: %s, %d%%, %u mV, usb %s (%u mV), %s; system %u mV, power chip %.1f C\n", b.present ? "present" : "none",
        b.percent, b.mv, b.usb ? "yes" : "no", b.vbus_mv, b.charging ? "charging" : "not charging", b.vsys_mv,
        b.temp10 / 10.0f);
  });
  halo_command("pwr", [](const char *a) {  // as the button pressed: pwr | pwr long
    __atomic_fetch_or(&pwr_ev, strstr(a, "long") ? HALO_PWR_LONG : HALO_PWR_CLICK, __ATOMIC_RELAXED);
  });
  halo_command("i2creg", [](const char *a) {  // (debug) i2creg A R — read any chip of the bus, i2creg A R V — write; hex
    unsigned ad = 0, r = 0, v = 0;
    const int n = sscanf(a, "%x %x %x", &ad, &r, &v);
    if (n < 2) return (void)LOG("i2creg A R [V] — hex\n");
    if (n == 3) halo_i2c_write((HaloI2c)(uintptr_t)ad, (uint8_t)r, (uint8_t)v);
    uint8_t b = 0;
    const bool ok = rd_locked((uint8_t)ad, (uint8_t)r, &b, 1);
    LOG("i2creg 0x%02x 0x%02x = 0x%02x%s\n", ad, r, b, ok ? "" : " (no answer)");
  });
  xTaskCreatePinnedToCore(touch_task, "touch", 3072, nullptr, 12, &task, 0);
  gpio_add_raw_irq_handler(HALO_PIN_TP_INT, tp_isr);
  gpio_set_irq_enabled(HALO_PIN_TP_INT, GPIO_IRQ_EDGE_FALL, true);
  irq_set_enabled(IO_IRQ_BANK0, true);
  LOG("touch: CST820 %s (id 0x%02X, INT mode 0x%02X), power chip AXP2101 %s\n", found ? "ok" : "NOT FOUND", id, mode,
      pmu ? "ok" : "NOT FOUND");
  return found;
}

#endif  // HALO_BOARD_RP2350_AMOLED18
