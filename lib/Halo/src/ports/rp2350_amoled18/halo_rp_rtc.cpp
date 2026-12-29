// The RP2350 board's clock chip, a PCF85063 (I2C 0x51) on the power chip's always-on line: with a battery it keeps the
// time while the board is off. At the start the system clock takes its time; after that the chip follows the system
// clock's jumps (the computer's "time" after a Load), written in the middle of a second so that its seconds turn with the
// system's. As ports/s3_amoled175/halo_rtc175g.cpp — and here it is the sleep's clock too: the RP2350's own low-power
// oscillator is good to a few percent, so what it counted asleep is checked against the chip (hr_resync).
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <sys/time.h>

#define RTC_VALID 1735689600  // 2025-01-01: earlier — not set

static HaloI2c rtc;
static int64_t base_us, base_sys_us;  // the monotonic and the system clock read together: a jump is a change between them
static bool write_due;
static uint32_t tick_ms;

static uint8_t bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t tobcd(int v) { return (uint8_t)((v / 10) << 4 | v % 10); }

// Days since 1970-01-01 of a civil date and back (H. Hinnant's algorithms)
static int64_t days_from(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + doe - 719468;
}
static void civil_from(int64_t z, int *y, int *m, int *d) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  *d = doy - (153 * mp + 2) / 5 + 1, *m = mp + (mp < 10 ? 3 : -9), *y = (int)(yoe + era * 400) + (*m <= 2);
}

static int64_t sys_us() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}
static void sys_set(int64_t us) {
  const timeval tv = {(time_t)(us / 1000000), (suseconds_t)(us % 1000000)};
  settimeofday(&tv, nullptr);
}
static void rebase() {
  base_us = esp_timer_get_time(), base_sys_us = sys_us();
}

int64_t hr_read_us() {
  uint8_t r[7];
  if (!rtc || !halo_i2c_read(rtc, 0x04, r, 7) || (r[0] & 0x80)) return 0;  // (bit 7 of the seconds: it stopped since it was set)
  const int64_t days = days_from(2000 + bcd(r[6]), bcd(r[5] & 0x1F), bcd(r[3] & 0x3F));
  const int64_t s = days * 86400 + bcd(r[2] & 0x3F) * 3600 + bcd(r[1] & 0x7F) * 60 + bcd(r[0] & 0x7F);
  return s >= RTC_VALID ? s * 1000000 : 0;
}

// The chip says whole seconds, and its seconds turn with the system clock's: off by less than a second, the system clock
// is right as far as anyone can tell; more — it is moved to the chip's nearest edge
void hr_resync() {
  const int64_t c = hr_read_us(), s = sys_us();
  if (!c || s < (int64_t)RTC_VALID * 1000000 || write_due) return rebase();
  if (s < c) sys_set(c);
  else if (s > c + 999999) sys_set(c + 999999);
  rebase();
}

static bool rtc_write(time_t t) {
  const int64_t days = t / 86400;
  const int s = t % 86400;
  int y, m, d;
  civil_from(days, &y, &m, &d);
  if (y < 2000 || y > 2099) return false;
  bool ok = halo_i2c_write(rtc, 0x00, 0x20);  // STOP: the divider waits
  const uint8_t v[7] = {tobcd(s % 60), tobcd(s / 60 % 60), tobcd(s / 3600), tobcd(d), (uint8_t)((days + 4) % 7), tobcd(m), tobcd(y % 100)};
  for (int i = 0; i < 7; i++) ok &= halo_i2c_write(rtc, 0x04 + i, v[i]);
  return ok & halo_i2c_write(rtc, 0x00, 0x00);
}

void hr_begin() {
  rtc = halo_i2c(0x51);
  const int64_t c = hr_read_us();
  if (c && time(nullptr) < RTC_VALID) sys_set(c), LOG("rtc: the time from the clock chip\n");
  else LOG("rtc: PCF85063 %s\n", !rtc ? "NOT FOUND" : c ? "ok" : "has no time yet (it is set with the first time the board gets)");
  rebase();
  halo_command("rtc", [](const char *) {
    const long long c = hr_read_us() / 1000000, s = time(nullptr);
    if (!rtc) LOG("rtc: PCF85063 not found\n");
    else if (!c) LOG("rtc: the chip's time is not set; system clock %s\n", s >= RTC_VALID ? "set" : "not set");
    else LOG("rtc: chip %lld, system %lld (%+lld s)\n", c, s, s - c);
  });
}

void hr_tick() {
  if (!rtc) return;
  if (millis() - tick_ms >= 1000) {  // has the system clock jumped (> 0.5 s off the monotonic one)?
    tick_ms = millis();
    const int64_t off = sys_us() - (base_sys_us + (esp_timer_get_time() - base_us));
    if (off > 500000 || off < -500000) write_due = true;
    rebase();
  }
  if (write_due && time(nullptr) >= RTC_VALID) {  // (0.492 s into a second: its first second after STOP is 0.508 s long)
    const int64_t s = sys_us(), us = s % 1000000;
    if (us >= 492000 && us < 522000) {
      write_due = false;
      const bool ok = rtc_write((time_t)(s / 1000000));
      rebase();
      LOG("rtc: %s\n", ok ? "the clock chip follows the new time" : "writing the clock chip FAILED");
    }
  }
}

#endif  // HALO_BOARD_RP2350_AMOLED18
