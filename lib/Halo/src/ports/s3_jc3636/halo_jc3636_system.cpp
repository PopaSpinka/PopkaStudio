// JC3636W518: sleep, BOOT button, diagnostic commands, and stubs for absent hardware.
//
// Sleep: the MCU stays awake on USB power and turns off the PWM backlight. Wake events (BOOT, touch, timer) are checked
// once per frame in hp_frame_end().
//
// Absent hardware: battery/PMIC, IMU/motion sensor, RTC. Audio DAC (PCM5100A) is not ported yet (HALO_NO_SPEAKER).
#include <sdkconfig.h>
#if defined(HALO_BOARD_JC3636)  // this board's port: other boards build their own
#include "halo_jc3636.h"

#include <driver/gpio.h>
#include <esp_timer.h>

static volatile bool sleep_req, wake_req;
static volatile uint32_t sleep_req_ms;
static bool asleep, boot_armed, touch_armed;
static uint32_t sleep_ms;
static int64_t asleep_at_us;
static uint8_t woke;

void halo_sleep(uint32_t ms) {
  sleep_req_ms = ms, sleep_req = true;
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
void halo_sleep_on_usb(bool) {}
void halo_stay_awake(bool) {}
uint64_t halo_sleep_us() {
  return 0;  // CPU does not deep-sleep on USB; backlight only
}

// Called once per frame after the frame is sent.
void hp_frame_end() {
  woke = 0;
  if (wake_req) wake_req = sleep_req = asleep = false;  // UI woke on its own
  if (sleep_req) {
    sleep_req = false;
    if (!asleep) asleep_at_us = esp_timer_get_time(), boot_armed = touch_armed = false;
    sleep_ms = sleep_req_ms, asleep = true;
  }
  if (!asleep) return;
  const int64_t gone_ms = (esp_timer_get_time() - asleep_at_us) / 1000;
  // Require release before arming BOOT/touch wake so the press that initiated sleep does not immediately wake it.
  HaloTouchSample s;
  const bool boot_up = gpio_get_level((gpio_num_t)HALO_PIN_BOOT) != 0;
  const bool finger = halo_touch_samples(&s, 1) > 0;
  if (boot_up) boot_armed = true;
  if (!finger) touch_armed = true;
  uint8_t w = 0;
  if (sleep_ms && gone_ms >= sleep_ms) w = HALO_WAKE_TIMER;
  else if (boot_armed && !boot_up) w = HALO_WAKE_BOOT;
  else if (touch_armed && finger) w = HALO_WAKE_TOUCH;
  if (!w) return;
  asleep = false, woke = w;
  if (w == HALO_WAKE_TOUCH) hu_swallow_touch();
  if (w == HALO_WAKE_BOOT) hf_swallow_boot();
}

// ---------- Rotation and display calibration serial commands ----------
void hp_rotate_commands() {
  halo_command("rotate", [](const char *a) {
    if (!a || !*a) return (void)LOG("rotate: current %d (0..3)\n", hd_rotation());
    const int r = atoi(a);
    if (r < 0 || r > 3) return (void)LOG("rotate 0..3\n");
    hd_set_rotation(r);
    halo_damage_all();
    LOG("rotate: %d\n", r);
  });
  halo_command("gap", [](const char *a) {
    int gx = 0, gy = 0;
    if (a && *a && sscanf(a, "%d %d", &gx, &gy) >= 1) hd_set_gap(gx, gy), halo_damage_all();
    hd_get_gap(&gx, &gy);
    LOG("gap: %d %d (controller RAM window offset)\n", gx, gy);
  });
  halo_command("fill", [](const char *a) {
    // Default blue: contrasts clearly against both white and black unwritten RAM edges.
    unsigned v = 0x001F;
    if (a && *a) sscanf(a, "%x", &v);
    LOG("fill: solid %04X\n", v);
    hd_fill(__builtin_bswap16((uint16_t)v));
  });
  halo_command("calib", [](const char *) {
    LOG("calib: border, edge ticks, center cross, top mark\n");
    hd_calib();
  });
}

// ---------- Motion / IMU: not present on this board ----------
bool halo_motion_begin(int) {
  return false;
}
bool halo_steps_begin() {
  return false;
}
uint32_t halo_steps() {
  return 0;
}
uint32_t halo_motion_count() {
  return 0;
}
bool halo_imu_begin() {
  return false;
}
bool halo_imu_read(HaloImu &) {
  return false;
}
void halo_imu_end() {}

#endif  // HALO_BOARD_JC3636
