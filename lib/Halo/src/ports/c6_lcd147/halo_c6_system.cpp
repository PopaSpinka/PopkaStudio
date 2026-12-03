// The Waveshare ESP32-C6-LCD-1.47: the BOOT button, sleep and what does not exist here. A part of the contract without
// hardware answers "no", the way the browser port does (studio/engine/halo_web.cpp), so interfaces simply do not offer
// it.
//
// Not on this board at all: a touch panel, a battery and its power chip (USB or 5 V only), a PWR button, a motion
// sensor, microphones, a speaker, I2C devices. The colour LED (WS2812B on GPIO8) is kept dark.
//
// Sleep: the processor stays up — the board is always on external power, and a sleeping one could not be loaded over
// USB. What the interface calls sleep is the backlight (power.h dims it or turns it off); frames go on, and the
// wake-ups (BOOT, the timer) are watched once a frame — as on the WT32-SC01 Plus.
#include <sdkconfig.h>
#if defined(HALO_BOARD_C6LCD147)  // this board's port: other boards build their own
#include "halo_c6.h"

#include <driver/gpio.h>

// ---------- BOOT (GPIO9, low while pressed) ----------
// A click — when pressed (once a press); long — still held after HALO_BOOT_LONG_MS. The commands boot and boot long do
// the same from the port
static volatile bool boot_cmd, boot_long_cmd;
static bool boot_down, boot_long_done = true, boot_swallow;
static uint32_t boot_down_ms;

bool halo_boot_click() {
  static uint8_t hist = 0xFF;
  hist = hist << 1 | (gpio_get_level((gpio_num_t)HALO_PIN_BOOT) ? 1 : 0);
  if (boot_cmd) return boot_cmd = false, true;
  if (boot_swallow) boot_swallow = false, boot_down = true, boot_down_ms = millis(), boot_long_done = false;
  if (!boot_down && (hist & 3) == 0) return boot_down_ms = millis(), boot_long_done = false, boot_down = true;
  if (boot_down && (hist & 3) == 3) boot_down = false, boot_long_done = true;
  return false;
}

bool halo_boot_long() {
  if (boot_long_cmd) return boot_long_cmd = false, true;
  if (boot_long_done || !boot_down || millis() - boot_down_ms < HALO_BOOT_LONG_MS) return false;
  return boot_long_done = true;
}

// The colour LED: one WS2812B — dark (it may come up lit after a reset: the line floats until a frame is sent)
static void rgb_off() {
  rgbLedWrite(HALO_PIN_RGB, 0, 0, 0);
}

void hs_begin() {
  pinMode(HALO_PIN_BOOT, INPUT_PULLUP);
  rgb_off();
  halo_command("boot", [](const char *a) { (strstr(a, "long") ? boot_long_cmd : boot_cmd) = true; });
  halo_command("rgb", [](const char *a) {  // rgb R G B — the colour LED (0..255 each; rgb — dark)
    int r = 0, g = 0, b = 0;
    sscanf(a, "%d %d %d", &r, &g, &b);
    rgbLedWrite(HALO_PIN_RGB, constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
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
  if (wake_req) wake_req = sleep_req = asleep = false;  // the interface woke up by itself: no sleep, asked or going on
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
  if (w == HALO_WAKE_BOOT) boot_swallow = true;  // (the press that woke it is not a click as well)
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

#endif  // HALO_BOARD_C6LCD147
