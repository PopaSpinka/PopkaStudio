// The RP2350 board's motion sensor, BOOT and sleep.
//
// The motion sensor — a QMI8658 (I2C 0x6B, INT1 on GPIO8), set up as on the ESP32-S3 boards (ports/s3_amoled175/
// halo_power.cpp tells why each register): at rest it either watches for motion itself (wake-on-motion: INT1 flips) or
// counts steps (its pedometer; then motion wakes nothing); a screen that asks gets the accelerometer and the gyroscope.
//
// BOOT is the flash's chip-select line: to read it both cores leave the flash alone for a few µs (hp_boot_poll).
//
// Sleep: halo_sleep asks, hp_frame_end — once that frame is on the panel — does it. On USB the board only pretends
// (asleep, its port would be gone): the same wake-ups, watched once a frame. For real it is the chip's SLEEP state: both
// cores stopped, the PLLs and the ring oscillator off, everything on the 12 MHz crystal and all of it gated but the pins
// and the microsecond timer — so the time goes on exactly, and a wake-up takes ~2 ms. (DORMANT stops the crystal too: a
// little less current, but its own oscillator counts the time to a few percent.) What wakes it: a touch, motion, PWR,
// BOOT — its line is let go for the sleep, the code waits in RAM — and the timer.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <USB.h>
#include <hardware/clocks.h>
#include <hardware/irq.h>
#include <hardware/pll.h>
#include <hardware/structs/ioqspi.h>
#include <hardware/structs/rosc.h>
#include <hardware/structs/scb.h>
#include <hardware/structs/sio.h>
#include <hardware/structs/systick.h>
#include <hardware/structs/usb.h>
#include <pico/runtime_init.h>

// ---------- BOOT ----------
static volatile bool boot_now;
bool hp_boot_down() {
  return boot_now;
}
void __no_inline_not_in_flash_func(hp_boot_poll)() {
  rp2040.idleOtherCore();
  const uint32_t irq = save_and_disable_interrupts();
  // The chip select let go: the pad's own pull-up holds it high, the button (1 k to ground) pulls it low
  hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB, IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
  for (const uint32_t t0 = timer_hw->timerawl; timer_hw->timerawl - t0 < 5;) tight_loop_contents();
  const bool down = !(sio_hw->gpio_hi_in & SIO_GPIO_HI_IN_QSPI_CSN_BITS);
  hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB, IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
  restore_interrupts(irq);
  rp2040.resumeOtherCore();
  boot_now = down;
}

// ---------- The motion sensor ----------
static HaloI2c imu;
static bool imu_on, imu_steps, imu_live;  // INT1 watched; the pedometer; accel + gyro data
static uint32_t steps_total, steps_chip, steps_read_ms;
static int imu_mg;  // the wake-on-motion threshold
static int64_t imu_live_us;
static volatile uint32_t imu_edges;
// Motion wakes the board only once it has lain still for SETTLE_US: put to sleep in a hand, it does not wake at once
#define SETTLE_US 1500000
static volatile int64_t imu_last_us = -SETTLE_US, imu_burst_us = -SETTLE_US;

static void __not_in_flash_func(imu_edge)() {
  const int64_t t = esp_timer_get_time();
  if (t - imu_last_us >= SETTLE_US) imu_burst_us = t;
  imu_last_us = t, imu_edges = imu_edges + 1;
}
static void __not_in_flash_func(imu_isr)() {
  const uint32_t ev = gpio_get_irq_event_mask(HALO_PIN_IMU_INT1);
  if (!ev) return;
  gpio_acknowledge_irq(HALO_PIN_IMU_INT1, ev);
  imu_edge();
}
static void imu_watch(bool on) {  // INT1's interrupt
  if (imu_on) gpio_set_irq_enabled(HALO_PIN_IMU_INT1, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, on);
}

static uint8_t imu_reg(uint8_t r) {
  uint8_t v = 0;
  halo_i2c_read(imu, r, &v, 1);
  return v;
}
static void imu_put(uint8_t r, uint8_t v) {
  halo_i2c_write(imu, r, v);
}
static bool imu_wait(uint8_t r, uint8_t mask, uint8_t want, int tries, int step_ms) {
  for (int i = 0; i < tries; i++) {
    if ((imu_reg(r) & mask) == want) return true;
    delay(step_ms);
  }
  return false;
}
static bool imu_cmd(uint8_t cmd, int tries, int step_ms) {  // a CTRL9 command: done (STATUSINT bit 7), acknowledged
  imu_put(0x0A, cmd);
  const bool done = imu_wait(0x2D, 0x80, 0x80, tries, step_ms);
  imu_put(0x0A, 0x00);
  imu_wait(0x2D, 0x80, 0x00, tries, step_ms);
  return done;
}
static bool imu_cal(const uint8_t (&cal)[8], uint8_t cmd, int tries, int step_ms) {
  for (int i = 0; i < 8; i++) imu_put(0x0B + i, cal[i]);
  return imu_cmd(cmd, tries, step_ms);
}

static bool imu_wom(int mg, int tries, int step_ms) {
  imu_put(0x02, 0x40), imu_put(0x08, 0x00), imu_put(0x06, 0x00);  // INT pins off, sensors off, no filters
  imu_put(0x03, 0x2C);                                              // ±8 g, low-power 128 Hz
  imu_put(0x0B, (uint8_t)mg), imu_put(0x0C, 0x80 | 0x20);           // the threshold; INT1 starting high, 32 samples skipped
  const bool done = imu_cmd(0x08, tries, step_ms);
  imu_put(0x08, 0x01), imu_put(0x02, 0x40 | 0x08);  // the accelerometer on, INT1 on
  return done;
}
static bool imu_pedometer(int tries, int step_ms) {
  imu_put(0x02, 0x40), imu_put(0x08, 0x00), imu_put(0x09, 0x80), imu_put(0x0B, 0x00);
  bool done = imu_cmd(0x08, tries, step_ms);  // (out of wake-on-motion)
  imu_put(0x06, 0x00), imu_put(0x03, 0x27);    // ±8 g, 62.5 Hz
  const uint8_t ped1[8] = {62, 0, 0xCC, 0x00, 0x66, 0x00, 0x02, 0x01}, ped2[8] = {250, 0, 25, 10, 0, 1, 0x02, 0x02};
  done &= imu_cal(ped1, 0x0D, tries, step_ms) && imu_cal(ped2, 0x0D, tries, step_ms);
  imu_put(0x08, 0x01), imu_put(0x09, 0x80 | 0x10);
  steps_chip = 0, steps_read_ms = millis();
  return done;
}
static bool imu_rest(int tries, int step_ms) {
  return imu_steps ? imu_pedometer(tries, step_ms) : imu_wom(imu_mg, tries, step_ms);
}

static void steps_poll() {  // the chip's count into steps_total (it starts from 0 when set up again)
  uint8_t b[3];
  if (!halo_i2c_read(imu, 0x5A, b, 3)) return;
  const uint32_t c = b[0] | b[1] << 8 | (uint32_t)b[2] << 16;
  steps_total += c >= steps_chip ? c - steps_chip : c;
  steps_chip = c, steps_read_ms = millis();
}

bool halo_steps_begin() {
  if (imu_steps) return true;
  if (!imu_mg) return LOG("steps: halo_motion_begin first\n"), false;
  imu_steps = true;
  if (imu_live) return true;  // (halo_imu_end comes back to them)
  imu_watch(false);
  const bool done = imu_pedometer(100, 5);
  imu_last_us = esp_timer_get_time();
  imu_watch(true);
  LOG("steps: the chip's pedometer (62.5 Hz; motion does not wake the board now)%s\n", done ? "" : ", settings NOT confirmed");
  halo_command("steps", [](const char *) {
    LOG("steps: %lu (the chip's count %lu)\n", (unsigned long)halo_steps(), (unsigned long)steps_chip);
  });
  return done;
}
uint32_t halo_steps() {
  if (imu_steps && imu && !imu_live && millis() - steps_read_ms >= 500) steps_poll();
  return steps_total;
}

static bool imu_find() {
  if (!imu) imu = halo_i2c(0x6B);
  return imu && imu_reg(0x00) == 0x05;
}

bool halo_motion_begin(int mg) {
  if (imu_live) halo_imu_end();
  if (!imu_find()) return LOG("motion: QMI8658 not found\n"), false;
  imu_put(0x60, 0xB0);  // reset; done when 0x4D reads 0x80
  if (!imu_wait(0x4D, 0xFF, 0x80, 100, 5)) return LOG("motion: QMI8658 reset failed\n"), false;
  imu_mg = constrain(mg, 1, 255);
  const bool done = imu_rest(100, 5);
  if (!imu_on) {
    gpio_init(HALO_PIN_IMU_INT1), gpio_pull_up(HALO_PIN_IMU_INT1);
    gpio_add_raw_irq_handler(HALO_PIN_IMU_INT1, imu_isr);
    imu_on = true;
    imu_watch(true);
    irq_set_enabled(IO_IRQ_BANK0, true);
  }
  LOG("motion: wake-on-motion %d mg (QMI8658 INT1)%s\n", mg, done ? "" : ", settings NOT confirmed");
  return done;
}
uint32_t halo_motion_count() {
  return imu_edges;
}

bool halo_imu_begin() {
  if (imu_live) return true;
  if (!imu_find()) return LOG("imu: QMI8658 not found\n"), false;
  imu_watch(false);
  if (imu_steps) steps_poll();
  imu_put(0x08, 0x00), imu_put(0x02, 0x40), imu_put(0x09, 0x00), imu_put(0x0B, 0x00);
  const bool done = imu_cmd(0x08, 20, 1);
  imu_put(0x03, 0x25), imu_put(0x04, 0x55), imu_put(0x06, 0x70);  // ±8 g, ±512 °/s, 224 Hz, the gyroscope's filter
  imu_put(0x08, 0x03);
  imu_live = true, imu_live_us = esp_timer_get_time();
  LOG("imu: accel + gyro on (224 Hz)%s\n", done ? "" : ", wake-on-motion exit NOT confirmed");
  return true;
}
bool halo_imu_read(HaloImu &out) {
  if (!imu_live || esp_timer_get_time() - imu_live_us < 170000) return false;  // (the gyroscope is starting)
  uint8_t b[14];
  if (!halo_i2c_read(imu, 0x33, b, sizeof(b))) return false;
  out.temp = (int8_t)b[1] + b[0] * (1.0f / 256);
  int16_t v[6];
  for (int i = 0; i < 6; i++) v[i] = (int16_t)(b[2 + 2 * i] | b[3 + 2 * i] << 8);
  out.ax = v[0] * (1.0f / 4096), out.ay = v[1] * (1.0f / 4096), out.az = v[2] * (1.0f / 4096);
  out.gx = v[3] * (1.0f / 64), out.gy = v[4] * (1.0f / 64), out.gz = v[5] * (1.0f / 64);
  return true;
}
void halo_imu_end() {
  if (!imu_live) return;
  imu_live = false;
  if (!imu_mg) return imu_put(0x08, 0x00), (void)LOG("imu: off\n");
  const bool done = imu_rest(20, 1);
  imu_last_us = esp_timer_get_time();  // (it was in a hand until now)
  imu_watch(true);
  LOG("imu: back to %s%s\n", imu_steps ? "the pedometer" : "wake-on-motion", done ? "" : ", settings NOT confirmed");
}

// ---------- Sleep ----------
static volatile bool req, wake_req;
static volatile uint32_t req_ms;
static volatile int holds;
static volatile bool on_usb_ok;
static bool asleep, boot_armed, touch_armed, told_usb;
static uint32_t downs_at, asleep_ms;
static int64_t asleep_at_us;
static uint8_t woke;
static volatile uint64_t slept_us;

void halo_sleep(uint32_t ms) {
  req_ms = ms, req = true;
}
uint8_t halo_woke() {
  return woke;
}
void halo_wake() {
  wake_req = true;
}
bool halo_asleep() {
  return asleep;
}
void halo_sleep_on_usb(bool on) {
  on_usb_ok = on;
}
void halo_stay_awake(bool hold) {
  __atomic_add_fetch(&holds, hold ? 1 : -1, __ATOMIC_RELAXED);
}
uint64_t halo_sleep_us() {
  return slept_us;
}

static const char *wake_name(uint8_t w) {
  return w == HALO_WAKE_TOUCH ? "touch" : w == HALO_WAKE_BOOT ? "BOOT" : w == HALO_WAKE_MOTION ? "motion" : "timer";
}
static bool finger_down() {
  HaloTouchSample s;
  return halo_touch_samples(&s, 1) > 0;
}
static bool motion_new() {  // the board lay still, and moved after it was put to sleep
  return imu_on && !imu_live && imu_burst_us > asleep_at_us;
}

// ---------- Really asleep ----------
static TaskHandle_t parker;
static volatile bool parked, unpark;
static int alarm_n = -1;
static volatile bool usb_kick;  // slept with a computer on the cable: it has to find the board anew
static int64_t pwr_until;       // PWR woke it: up till the power chip tells what the press was
static int64_t usb_test_until;  // (the command usbsleep) really asleep on USB too, till then

static inline void deep(bool on) {
  if (on) hw_set_bits(&scb_hw->scr, M33_SCR_SLEEPDEEP_BITS);
  else hw_clear_bits(&scb_hw->scr, M33_SCR_SLEEPDEEP_BITS);
}

static void __no_inline_not_in_flash_func(park_here)() {
  const uint32_t irq = save_and_disable_interrupts(), tick = systick_hw->csr;
  systick_hw->csr = tick & ~M33_SYST_CSR_TICKINT_BITS;
  deep(true);
  parked = true;
  __sev();
  while (!unpark) __wfe();
  deep(false);
  systick_hw->csr = tick;
  parked = false;
  restore_interrupts(irq);
}
static void park_task(void *) {  // core 0 for the time of a sleep: it stops in RAM till core 1 is back
  for (;;) ulTaskNotifyTake(pdTRUE, portMAX_DELAY), park_here();
}

// Core 1, in RAM, the flash's chip select let go: till an interrupt of a pin, of BOOT or of the timer is pending (they are
// off for the core — a pending one still ends the wait)
static void __no_inline_not_in_flash_func(wait_here)() {
  hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB, IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
  for (const uint32_t t0 = timer_hw->timerawl; timer_hw->timerawl - t0 < 10;) tight_loop_contents();
  ioqspi_hw->proc1_irq_ctrl.inte = IO_QSPI_PROC1_INTE_GPIO_QSPI_SS_LEVEL_LOW_BITS;
  deep(true);
  __dsb();
  __wfi();
  deep(false);
  ioqspi_hw->proc1_irq_ctrl.inte = 0;
  boot_now = !(sio_hw->gpio_hi_in & SIO_GPIO_HI_IN_QSPI_CSN_BITS);
  hw_write_masked(&ioqspi_hw->io[1].ctrl, GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB, IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS);
}

static void pwr_isr() {  // (only to end a sleep: PWR down; the power chip has something to say — PWR, a cable)
  for (int p : {HALO_PIN_PWR, HALO_PIN_PMU_IRQ})
    if (const uint32_t ev = gpio_get_irq_event_mask(p)) gpio_acknowledge_irq(p, ev);
}
static void pwr_watch(bool on) {
  if (on) gpio_acknowledge_irq(HALO_PIN_PWR, GPIO_IRQ_EDGE_RISE), gpio_acknowledge_irq(HALO_PIN_PMU_IRQ, GPIO_IRQ_EDGE_FALL);
  gpio_set_irq_enabled(HALO_PIN_PWR, GPIO_IRQ_EDGE_RISE, on), gpio_set_irq_enabled(HALO_PIN_PMU_IRQ, GPIO_IRQ_EDGE_FALL, on);
}

// The USB transceiver asleep: with its clock stopped its receivers hang on open lines, ~1 mA (a meter in the cable). Its
// pull-up off, both lines held down — a host sees nobody there
static uint32_t phy[3];
static void usb_phy(bool off) {
  if (off) {
    phy[0] = usb_hw->phy_direct, phy[1] = usb_hw->phy_direct_override, phy[2] = usb_hw->sie_ctrl;
    hw_clear_bits(&usb_hw->sie_ctrl, USB_SIE_CTRL_PULLUP_EN_BITS);
    usb_hw->phy_direct = phy[0] | USB_USBPHY_DIRECT_DP_PULLDN_EN_BITS | USB_USBPHY_DIRECT_DM_PULLDN_EN_BITS;
    usb_hw->phy_direct_override = phy[1] | USB_USBPHY_DIRECT_OVERRIDE_DP_PULLDN_EN_OVERRIDE_EN_BITS | USB_USBPHY_DIRECT_OVERRIDE_DM_PULLDN_EN_OVERRIDE_EN_BITS;
  } else {
    usb_hw->phy_direct_override = phy[1], usb_hw->phy_direct = phy[0], usb_hw->sie_ctrl = phy[2];
  }
}

enum : uint8_t { WOKE_PWR = 0x80 };  // (sleep_now's own, not a HALO_WAKE_*: PWR, or the power chip's word)

// One sleep, ms at most (0 — no timer); motion — whether INT1 may end it
static uint8_t sleep_now(uint32_t ms, bool motion) {
  if (ms && ms < 5) return vTaskDelay(pdMS_TO_TICKS(ms) + 1), HALO_WAKE_TIMER;
  ht_bus_lock();  // (nobody is in the middle of an I2C transfer)
  ht_doze();
  hc_watchdog(false);
  const int64_t t0 = esp_timer_get_time(), end = ms ? t0 + ms * 1000ll : INT64_MAX;
  const uint32_t te = GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, edges0 = imu_edges;
  gpio_set_irq_enabled(HALO_PIN_TE, te, false);
  imu_watch(motion);
  pwr_watch(true);

  unpark = false;
  xTaskNotifyGive(parker);
  while (!parked) tight_loop_contents();
  const uint32_t irq = save_and_disable_interrupts(), tick = systick_hw->csr;
  systick_hw->csr = tick & ~M33_SYST_CSR_TICKINT_BITS;
  uint32_t was[2];  // only these may end the wait
  for (int n = 0; n < 2; n++) was[n] = irq_get_mask_n(n), irq_set_mask_n_enabled(n, was[n], false);
  const uint aq = timer_hardware_alarm_get_irq_num(timer_hw, alarm_n);
  irq_clear(aq), irq_clear(IO_IRQ_QSPI);
  irq_set_enabled(IO_IRQ_BANK0, true), irq_set_enabled(IO_IRQ_QSPI, true), irq_set_enabled(aq, true);

  // Everything onto the crystal, the rest off
  clock_configure_undivided(clk_ref, CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC, 0, XOSC_HZ);
  clock_configure_undivided(clk_sys, CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLK_REF, 0, XOSC_HZ);
  usb_phy(true);
  clock_stop(clk_adc), clock_stop(clk_usb), clock_stop(clk_peri), clock_stop(clk_hstx);
  pll_deinit(pll_sys), pll_deinit(pll_usb);
  const uint32_t rosc = rosc_hw->ctrl;
  rosc_hw->ctrl = (rosc & ~ROSC_CTRL_ENABLE_BITS) | (ROSC_CTRL_ENABLE_VALUE_DISABLE << ROSC_CTRL_ENABLE_LSB);
  const uint32_t en0 = clocks_hw->sleep_en0, en1 = clocks_hw->sleep_en1;
  clocks_hw->sleep_en0 = CLOCKS_SLEEP_EN0_CLK_SYS_IO_BITS | CLOCKS_SLEEP_EN0_CLK_SYS_PADS_BITS;
  clocks_hw->sleep_en1 = CLOCKS_SLEEP_EN1_CLK_SYS_TIMER0_BITS | CLOCKS_SLEEP_EN1_CLK_REF_TICKS_BITS | CLOCKS_SLEEP_EN1_CLK_SYS_TICKS_BITS;

  bool tp = false, mo = false, pwr = false, boot = false;
  for (;;) {
    const int64_t left = end - esp_timer_get_time();
    if (left <= 0) break;
    // (the timer's alarm compares 32 bits: a longer sleep — an hour at a time)
    timer_hw->intr = 1u << alarm_n;  // (a one clears: the other alarms' stay)
    hw_set_bits(&timer_hw->inte, 1u << alarm_n);
    timer_hw->alarm[alarm_n] = (uint32_t)(esp_timer_get_time() + min<int64_t>(left, 3600000000ll));
    wait_here();
    timer_hw->armed = 1u << alarm_n;
    timer_hw->intr = 1u << alarm_n;
    irq_clear(aq);
    tp = gpio_get_irq_event_mask(HALO_PIN_TP_INT), mo = gpio_get_irq_event_mask(HALO_PIN_IMU_INT1);
    pwr = gpio_get_irq_event_mask(HALO_PIN_PWR) || gpio_get_irq_event_mask(HALO_PIN_PMU_IRQ), boot = boot_now;
    if (tp || mo || pwr || boot) break;
  }

  clocks_hw->sleep_en0 = en0, clocks_hw->sleep_en1 = en1;
  rosc_hw->ctrl = rosc;
  while (!(rosc_hw->status & ROSC_STATUS_STABLE_BITS)) tight_loop_contents();
  runtime_init_clocks();
  usb_phy(false);
  irq_set_enabled(IO_IRQ_BANK0, false), irq_set_enabled(IO_IRQ_QSPI, false), irq_set_enabled(aq, false);
  for (int n = 0; n < 2; n++) irq_set_mask_n_enabled(n, was[n], true);
  systick_hw->csr = tick;
  unpark = true;
  __sev();
  restore_interrupts(irq);  // (the touch's and the sensor's own interrupts run now)
  while (parked) tight_loop_contents();

  pwr_watch(false);
  gpio_set_irq_enabled(HALO_PIN_TE, te, true);
  imu_watch(!imu_live);
  hc_flash_clock();
  hc_watchdog(true);
  ht_bus_unlock();
  slept_us = slept_us + (esp_timer_get_time() - t0);
  if (pwr) return WOKE_PWR;
  if (boot) return HALO_WAKE_BOOT;
  if (tp) return ht_kick(), HALO_WAKE_TOUCH;
  if (mo || imu_edges != edges0) {  // (a finger moves the board too: a report of it means a touch)
    vTaskDelay(pdMS_TO_TICKS(4));
    return finger_down() ? HALO_WAKE_TOUCH : HALO_WAKE_MOTION;
  }
  return HALO_WAKE_TIMER;
}

// Asleep till a wake-up the sketch should see (0 — PWR: up, and the power chip's word goes the usual way). Motion that is
// not new — the board still moves since it was put to sleep — is not listened to for 300 ms, then again
static uint8_t sleep_real() {
  static int64_t deaf_until;
  for (;;) {
    const int64_t now = esp_timer_get_time(), gone_ms = (now - asleep_at_us) / 1000;
    if (asleep_ms && gone_ms >= asleep_ms) return HALO_WAKE_TIMER;
    uint32_t ms = asleep_ms ? (uint32_t)(asleep_ms - gone_ms) : 0;
    if (usb_test_until) {
      if (now >= usb_test_until) return usb_test_until = 0, on_usb_ok = false, 0;
      const uint32_t t = (uint32_t)((usb_test_until - now) / 1000) + 1;
      ms = ms ? min(ms, t) : t;
    }
    const bool deaf = now < deaf_until;
    if (deaf) {
      const uint32_t d = (uint32_t)((deaf_until - now) / 1000) + 1;
      ms = ms ? min(ms, d) : d;
    }
    const uint8_t w = sleep_now(ms, imu_on && !imu_live && !imu_steps && !deaf);
    if (w == WOKE_PWR) return ht_usb_now(), pwr_until = esp_timer_get_time() + 1000000, 0;
    if (w == HALO_WAKE_TIMER && !(asleep_ms && (esp_timer_get_time() - asleep_at_us) / 1000 >= asleep_ms)) continue;
    if (w == HALO_WAKE_MOTION && !motion_new()) {
      deaf_until = esp_timer_get_time() + 300000;
      continue;
    }
    return w;
  }
}

void hp_begin() {  // (on core 1: the frames' core, its interrupts)
  xTaskCreatePinnedToCore(park_task, "park", 1024, nullptr, configMAX_PRIORITIES - 1, &parker, 0);
  alarm_n = timer_hardware_alarm_claim_unused(timer_hw, false);
  if (alarm_n >= 0) timer_hardware_alarm_set_callback(timer_hw, alarm_n, [](uint) {});
  gpio_add_raw_irq_handler_masked(1u << HALO_PIN_PWR | 1u << HALO_PIN_PMU_IRQ, pwr_isr);
  for (int p : {0, 1, 26, 27, 28, 29}) gpio_disable_pulls(p), gpio_set_input_enabled(p, false);  // (nothing of ours on them:
                                                                                                // the test pads, the card)
  // (an instrument: the current asleep, read by a meter in the USB cable) usbsleep S — for S seconds a sleep is a real one
  // on USB too; its port is gone meanwhile and comes back by itself
  halo_command("usbsleep", [](const char *a) {
    usb_test_until = esp_timer_get_time() + max(1, atoi(a)) * 1000000ll, on_usb_ok = true;
    LOG("sleep: for real on USB too, %d s\n", max(1, atoi(a)));
  });
}
void hp_loop() {  // (the loop task)
  if (!usb_kick) return;
  usb_kick = false;
  USB.disconnect();
  USB.connect();
}

static uint8_t awake_frames;
void hp_frame_end() {
  woke = 0;
  if (wake_req) wake_req = req = asleep = false;
  if (req) {
    req = false;
    if (!asleep) asleep_at_us = esp_timer_get_time(), boot_armed = touch_armed = false, downs_at = ht_touch_downs();
    asleep_ms = req_ms, asleep = true;
  }
  if (!asleep) {
    if (awake_frames < 20 && ++awake_frames == 20) ht_undoze();  // (awake, not just the minute's frame)
    return;
  }
  awake_frames = 0;
  const int64_t now = esp_timer_get_time(), gone_ms = (now - asleep_at_us) / 1000;
  const bool boot_up = !hp_boot_down(), finger = finger_down();  // (BOOT and a touch count once released)
  if (boot_up) boot_armed = true;
  if (!finger) touch_armed = true;
  uint8_t w = 0;
  if (boot_armed && !boot_up) w = HALO_WAKE_BOOT;
  else if (touch_armed && (finger || ht_touch_downs() != downs_at)) w = HALO_WAKE_TOUCH;
  else if (asleep_ms && gone_ms >= asleep_ms) w = HALO_WAKE_TIMER;
  else if (motion_new()) w = HALO_WAKE_MOTION;
  if (w) {
    LOG("sleep: %.1f s up (USB or held), woke by %s\n", gone_ms / 1000.0f, wake_name(w));
  } else {
    const HaloBattery b = halo_battery();
    const bool usb = !b.ok || b.usb, pwr = gpio_get(HALO_PIN_PWR) || now < pwr_until;
    if (!holds && !ha_busy() && (!usb || on_usb_ok) && boot_up && !finger && !pwr && alarm_n >= 0) {
      if (usb) usb_kick = true;
      w = sleep_real();
      LOG("sleep: %.1f s, woke by %s\n", (esp_timer_get_time() - asleep_at_us) / 1e6f, w ? wake_name(w) : "PWR or the power chip");
    } else if (usb && !on_usb_ok && !told_usb) {
      told_usb = true;
      LOG("sleep: on USB power — staying up, waking the same way (halo_sleep_on_usb to really sleep)\n");
    }
  }
  if (!w) return;
  asleep = false, woke = w;
  if (w == HALO_WAKE_TOUCH) hu_swallow_touch();
  if (w == HALO_WAKE_BOOT) hf_swallow_boot();
}

#endif  // HALO_BOARD_RP2350_AMOLED18
