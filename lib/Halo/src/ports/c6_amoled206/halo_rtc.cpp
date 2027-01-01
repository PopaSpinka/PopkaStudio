// PCF85063: the hardware clock is UTC. Keep the oscillator's settings, never
// import an invalid/stopped date, and follow explicit system clock changes.
#include <sdkconfig.h>
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"
#include <sys/time.h>

namespace {
constexpr time_t RTC_VALID = 1735689600;  // 2025-01-01
static HaloI2c rtc;
static int64_t base_us, base_sys_us;
static bool write_due;
static uint32_t tick_ms;

static int bcd(uint8_t v) {
  return (v & 15) < 10 && (v >> 4) < 10 ? (v >> 4) * 10 + (v & 15) : -1;
}
static uint8_t tobcd(int v) { return (uint8_t)((v / 10) << 4 | v % 10); }
// Gregorian civil date algorithms (days since 1970-01-01), independent of TZ.
static int64_t days_from(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return (int64_t)era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
static void civil_from(int64_t z, int &y, int &m, int &d) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1, m = mp + (mp < 10 ? 3 : -9);
  y = (int)(yoe + era * 400) + (m <= 2);
}
static int64_t sys_us() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}
static void rebase() { base_us = esp_timer_get_time(), base_sys_us = sys_us(); }

static time_t rtc_read() {
  uint8_t ctrl, r[7];
  if (!rtc || !halo_i2c_read(rtc, 0, &ctrl, 1) || (ctrl & 0x28) ||
      !halo_i2c_read(rtc, 4, r, 7) || (r[0] & 0x80)) return 0;
  // STOP or 12-hour mode above: do not interpret either as a running 24h clock.
  const int s = bcd(r[0] & 0x7F), min = bcd(r[1] & 0x7F), h = bcd(r[2] & 0x3F);
  const int d = bcd(r[3] & 0x3F), m = bcd(r[5] & 0x1F), yy = bcd(r[6]);
  if (s < 0 || s > 59 || min < 0 || min > 59 || h < 0 || h > 23 ||
      d < 1 || d > 31 || m < 1 || m > 12 || yy < 0) return 0;
  const int64_t days = days_from(2000 + yy, m, d);
  int y2, m2, d2;
  civil_from(days, y2, m2, d2);
  if (y2 != 2000 + yy || m2 != m || d2 != d) return 0;
  return (time_t)(days * 86400 + h * 3600 + min * 60 + s);
}

static bool rtc_write(time_t t) {
  if (!rtc || t < RTC_VALID) return false;
  const int64_t days = t / 86400;
  const int seconds = t % 86400;
  int y, m, d;
  civil_from(days, y, m, d);
  if (y < 2000 || y > 2099) return false;
  uint8_t ctrl;
  if (!halo_i2c_read(rtc, 0, &ctrl, 1)) return false;
  // Preserve the capacitor/offset controls. Switch to 24h and stop the divider.
  const uint8_t running = ctrl & ~0x28;
  if (!halo_i2c_write(rtc, 0, running | 0x20)) return false;
  const uint8_t values[7] = {tobcd(seconds % 60), tobcd(seconds / 60 % 60), tobcd(seconds / 3600),
                            tobcd(d), (uint8_t)((days + 4) % 7), tobcd(m), tobcd(y % 100)};
  bool ok = true;
  for (int i = 0; i < 7 && ok; ++i) ok = halo_i2c_write(rtc, 4 + i, values[i]);
  // Leave STOP set after a partial write: never publish that date as valid.
  // A later retry rewrites all seven registers before restarting the divider.
  return ok && halo_i2c_write(rtc, 0, running);
}
}  // namespace

void hr_begin() {
  rtc = halo_i2c(0x51);
  const time_t chip = rtc_read(), system = time(nullptr);
  if (chip >= RTC_VALID && system < RTC_VALID) {
    const timeval tv = {chip, 0};
    settimeofday(&tv, nullptr);
  } else if (rtc && system >= RTC_VALID && (chip < RTC_VALID || llabs((long long)system - chip) > 1)) {
    write_due = true;
  }
  rebase();
  halo_command("rtc", [](const char *) {
    LOG("rtc: chip %lld, system %lld%s\n", (long long)rtc_read(), (long long)time(nullptr),
        rtc ? "" : " (PCF85063 not found)");
  });
}

void hr_tick() {
  if (!rtc) return;
  if (millis() - tick_ms >= 1000) {
    tick_ms = millis();
    const int64_t off = sys_us() - (base_sys_us + esp_timer_get_time() - base_us);
    if (off > 500000 || off < -500000) write_due = true;
    rebase();
  }
  if (!write_due) return;
  const int64_t now = sys_us(), fraction = now % 1000000;
  // PCF85063's first second after STOP is released lasts ~0.508 seconds.
  if (now / 1000000 >= RTC_VALID && fraction >= 492000 && fraction < 522000) {
    write_due = !rtc_write((time_t)(now / 1000000));
    rebase();
  }
}
#endif  // HALO_BOARD_C6AMOLED206
