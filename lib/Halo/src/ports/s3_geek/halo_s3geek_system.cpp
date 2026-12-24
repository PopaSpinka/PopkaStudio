// The Waveshare ESP32-S3-GEEK: the BOOT button (GPIO 0), backlight-based sleep, and honest stubs for hardware this
// board does not have.
//
// Not on this board: a touch panel, a battery and power chip (USB-A 5 V only), a PWR button, a motion sensor,
// microphones, a speaker, I2C peripherals, or an RGB LED.
//
// Sleep: the processor stays up — the board is powered over USB, and a sleeping one could not be loaded over USB.
// What the interface calls sleep is the backlight (power.h dims it or turns it off); frames go on, and wake-ups
// (BOOT, the timer) are watched once a frame.
#include <sdkconfig.h>
#if defined(HALO_BOARD_S3GEEK)  // this board's port: other boards build their own
#include "halo_s3geek.h"

#include <driver/gpio.h>

// ---------- BOOT (GPIO 0, low while pressed) ----------
// Click fires on release (only when held < S3GEEK_BOOT_LONG_MS and not swallowed by wake-up), so a long press never
// triggers a false short click. Serial commands: "boot", "boot double" (or "boot 2"), "boot long".
#define S3GEEK_BOOT_LONG_MS 700
static volatile int boot_cmd;
static volatile bool boot_long_cmd;
static bool boot_down, boot_long_done = true, boot_swallow;
static uint32_t boot_down_ms;

bool halo_boot_click() {
  static uint8_t hist = 0xFF;
  hist = hist << 1 | (gpio_get_level((gpio_num_t)HALO_PIN_BOOT) ? 1 : 0);
  if (boot_cmd > 0) {
    boot_cmd = boot_cmd - 1;
    return true;
  }
  if (boot_swallow) {
    boot_swallow = false, boot_down = true, boot_long_done = true;
    return false;
  }
  if (!boot_down && (hist & 3) == 0) {
    boot_down = true, boot_down_ms = millis(), boot_long_done = false;
    return false;
  }
  if (boot_down && (hist & 3) == 3) {
    const bool clicked = !boot_long_done;
    boot_down = false, boot_long_done = true;
    return clicked;
  }
  return false;
}

bool halo_boot_long() {
  if (boot_long_cmd) return boot_long_cmd = false, true;
  if (boot_long_done || !boot_down || millis() - boot_down_ms < S3GEEK_BOOT_LONG_MS) return false;
  return boot_long_done = true;
}

void hs_begin() {
  pinMode(HALO_PIN_BOOT, INPUT_PULLUP);
  halo_command("boot", [](const char *a) {
    if (strstr(a, "long")) boot_long_cmd = true;
    else if (strstr(a, "double") || strstr(a, "2")) boot_cmd = 2;
    else boot_cmd = 1;
  });
}

// ---------- No touch panel ----------
int halo_touch_samples(HaloTouchSample *, int) {
  return 0;
}

// ---------- No I2C devices ----------
HaloI2c halo_i2c(uint8_t) {
  return nullptr;
}
bool halo_i2c_write(HaloI2c, uint8_t, uint8_t) {
  return false;
}
bool halo_i2c_read(HaloI2c, uint8_t, uint8_t *, int) {
  return false;
}

uint8_t halo_pwr_event() {
  return 0;
}

void halo_palm_listen(bool) {}
bool halo_touch_palm() {
  return false;
}
bool halo_palm_near() {
  return false;
}

HaloBattery halo_battery() {
  HaloBattery b = {};
  b.percent = -1;
  return b;
}

// ---------- Sleep: the backlight ----------
static volatile bool sleep_req, wake_req;
static volatile uint32_t sleep_req_ms;
static bool asleep, boot_armed;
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
  return 0;
}

// Once a frame, after it is on the screen
void hp_frame_end() {
  woke = 0;
  if (wake_req) wake_req = sleep_req = asleep = false;
  if (sleep_req) {
    sleep_req = false;
    if (!asleep) asleep_at_us = esp_timer_get_time(), boot_armed = false;
    sleep_ms = sleep_req_ms, asleep = true;
  }
  if (!asleep) return;
  const int64_t gone_ms = (esp_timer_get_time() - asleep_at_us) / 1000;
  // BOOT counts once released: the press that put the board to sleep is not a wake-up
  const bool pressed = !gpio_get_level((gpio_num_t)HALO_PIN_BOOT);
  if (!pressed) boot_armed = true;
  uint8_t w = 0;
  if (sleep_ms && gone_ms >= sleep_ms) w = HALO_WAKE_TIMER;
  else if (boot_armed && pressed) w = HALO_WAKE_BOOT;
  if (!w) return;
  asleep = false, woke = w;
  if (w == HALO_WAKE_BOOT) boot_swallow = true;
}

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

// ---------- No sound ----------
static int volume = 60;

bool halo_audio_begin(HaloAudioFill, int) {
  return false;
}
void halo_audio_volume(int v) {
  volume = constrain(v, 0, 100);
}
int halo_audio_get_volume() {
  return volume;
}
int halo_mic_begin(int) {
  return 0;
}
int halo_mic_read(int16_t *, int) {
  return 0;
}
float halo_mic_db() {
  return -90;
}
void halo_mic_db2(float &mic1, float &mic2) {
  mic1 = mic2 = -90;
}
void halo_mic_end() {}

#endif  // HALO_BOARD_S3GEEK
