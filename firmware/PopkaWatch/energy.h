// energy.h — where the battery goes (26 Nov 2026: the 2.06 on a battery "eats it fast"). The power chip (AXP2101) has
// no current meter — only the battery's voltage and its own percent — so the watch counts its own day instead: how long
// the screen was on, in Always On, dark; how long the processor really slept (lib/Halo: halo_sleep_us — the rest of
// Always On it was up: the minute's frame, or held up by Wi-Fi or sound); Wi-Fi's radio time, its joins, the clock's
// syncs and those that found no network; and the battery every 5 minutes. Each counted apart on battery and on USB; on
// battery also since the last time it was unplugged (the session: its % per hour against these shares — where it went).
// Commands: energy — the summary; energy log — the battery's samples (the last 24 h); energy reset — counts from now
// (the kept run and hours cleared too);
// energy hist — the kept hours (energy hist now — close this hour now, energy hist clear).
// power.h calls energy_tick every frame with its mode; the frames stop while the board really sleeps, so the time
// since the last tick goes to the mode it slept in.
// The battery run as a face shows it (en_run_s — Dot flow's "On battery", 29 Nov 2026: how long the watch lasts):
// kept by the wall clock in NVS ("enrun": u — unplugged, a — last seen on battery, every EN_ALIVE_S; e — ended), so
// it goes on over a restart on battery and, gone flat, the run ends where it was last seen (plugged in — at that).
#pragma once
#include <Preferences.h>
// How long it has run on battery (s) — the run now (on = true) or, on USB, the last one (on = false); −1 — none yet
static int32_t en_run_s(bool &on);

enum { EN_ON, EN_AOD, EN_DARK, EN_MODES };  // the screen: on (awake, or on its way), Always On, dark

#ifndef __EMSCRIPTEN__
enum { EN_BAT, EN_USB };
#define EN_CAP_MAH 400        // Waveshare's battery for the 2.06 (42728, 400 mAh): only for the estimate in mA
#define EN_SAMPLE_US (5 * 60 * 1000000ll)
#define EN_SAMPLES 288        // 24 h of samples

struct EnCount {
  int64_t mode_us[EN_MODES], slept_us, wifi_us;
  uint32_t joins, syncs, nonet;
};
struct EnSample {
  uint16_t min;   // minutes since the start
  int8_t pct;     // -1 — no battery
  uint8_t flags;  // 1 — on USB, 2 — charging
  uint16_t mv;
};
static EnCount en_c[2];         // since the start (or energy reset), on battery and on USB
static EnCount en_sess;         // on battery: the counts when it was last unplugged (the session = now − this)
static int64_t en_sess_us = -1; // when it was unplugged (−1 — not on battery yet)
static int8_t en_sess_pct;
static uint16_t en_sess_mv;
// The last reading on battery: plugged in again (to read this), the run ends there — not at the reading, and not at the
// charger's first percent (it jumps up as the charge starts)
static int64_t en_bat_us;
static int8_t en_bat_pct;
static uint16_t en_bat_mv;
static int64_t en_last_us, en_sample_us = -EN_SAMPLE_US, en_t0_us;
static uint64_t en_slept_seen;
static int en_src = -1;         // EN_BAT / EN_USB at the last tick
static int en_mode = EN_ON;     // the screen at the last tick (the time since — the sleep too — is its)
static EnSample *en_ring;       // (PSRAM)
static int en_ring_n, en_ring_head;
#if FN_WIFI
static volatile int64_t en_wifi_on_us;  // the radio started (0 — off)
static volatile uint32_t en_joins_n;
static portMUX_TYPE en_mux = portMUX_INITIALIZER_UNLOCKED;
#endif

static int en_source(const HaloBattery &b) {
  return !b.ok || b.usb ? EN_USB : EN_BAT;
}

// ---------- The hours, kept (NVS "enhist"; 29 Nov 2026 — the user wears the watch for a day and the log must outlive a
// restart or a flat battery): each hour — when it ended, the battery (%, mV, on USB / charging), how it went (the screen
// on, Always On, dark — minutes; really asleep, % of the hour; the Wi-Fi radio, s; syncs and of them without the network;
// wake-ups). EN_HOURS of them, a ring; written while the screen stands still (a flash write stops both cores). The
// command energy hist (energy hist clear)
struct EnHour {
  uint32_t t;                            // its end (unix s; 0 — the clock was not set)
  int8_t pct;
  uint8_t flags;                         // 1 — on USB at its end, 2 — charging, 4 — it was on USB some of the time
  uint16_t mv;
  uint8_t on_m, aod_m, dark_m, slept_pc;
  uint16_t wifi_s;
  uint8_t syncs, nonet, wakes, pad;
};
#define EN_HOURS 48
#define EN_HOUR_US (3600 * 1000000ll)
PW_COLD(EnHour, en_hist, [EN_HOURS]);
static uint8_t en_hist_n, en_hist_head;  // (how many; the next to write)
static bool en_hist_dirty;
static int64_t en_hour_us = -1;          // the hour's start
static EnCount en_hour_c[2];             // the counts then
static uint32_t en_hour_wakes;
static volatile uint32_t en_wakes;       // the screen woken (power.h: energy_wake)

// ---------- The battery run, kept (NVS "enrun"; unix s, 0 — none) ----------
#define EN_ALIVE_S 300  // on battery: "still here" written this often (the end of a run that went flat)
static uint32_t en_run_u, en_run_a, en_run_e;
static bool en_run_seen;  // (its first look: with the source known and the wall clock right)
static volatile bool en_kept_ready;  // the kept run and hours read from NVS (energy_build: the frames start before it — a
                                     // first look then saw no run and the one kept stayed open; 29 Nov 2026)
static uint8_t en_run_dirty;  // to write: 1 — "still here", 2 — all (written only while the screen is still: Always On, dark)
static void en_run_save(bool all) {
  Preferences p;
  if (!p.begin("enrun", false)) return;
  if (all) p.putUInt("u", en_run_u), p.putUInt("e", en_run_e);
  p.putUInt("a", en_run_a);
  p.end();
}
static void en_run_load() {
  Preferences p;
  if (!p.begin("enrun", true)) return;
  en_run_u = p.getUInt("u", 0), en_run_a = p.getUInt("a", 0), en_run_e = p.getUInt("e", 0);
  p.end();
}
// Every frame (energy_tick), once the wall clock is right: unplugged — a run starts; plugged in — it ends; on battery —
// "still here" now and then. The first look after a start: on battery with a run going — it goes on (a restart); on USB
// with one going — it went flat (or off) where it was last seen. Written only while the screen stands still (mode —
// Always On or dark: a flash write stops both cores for tens of ms — on the way out of Always On that froze the zoom,
// then the spring caught up at once; 29 Nov 2026)
static void en_run_tick(int src, bool changed, int mode) {
  if (!en_kept_ready || !halo_clock_valid()) return;
  const uint32_t t = (uint32_t)time(nullptr);
  if (!en_run_seen) {
    en_run_seen = true;
    if (src == EN_USB && en_run_u && !en_run_e) en_run_e = en_run_a ? en_run_a : t, en_run_dirty = 2;
    if (src == EN_BAT && (!en_run_u || en_run_e)) en_run_u = en_run_a = t, en_run_e = 0, en_run_dirty = 2;
  } else if (changed && src == EN_BAT) en_run_u = en_run_a = t, en_run_e = 0, en_run_dirty = 2;
  else if (changed && en_run_u && !en_run_e) en_run_e = en_run_a = t, en_run_dirty = 2;
  else if (src == EN_BAT && en_run_u && t - en_run_a >= EN_ALIVE_S && mode != EN_ON) en_run_a = t, en_run_dirty |= 1;
  if (en_run_dirty && mode != EN_ON) en_run_save(en_run_dirty >= 2), en_run_dirty = 0;
}
static int32_t en_run_s(bool &on) {
  on = en_src == EN_BAT;
  if (en_run_seen && en_run_u) {
    const uint32_t end = on && !en_run_e ? (uint32_t)time(nullptr) : en_run_e ? en_run_e : en_run_a;
    return end > en_run_u ? (int32_t)(end - en_run_u) : 0;
  }
  if (on && en_sess_us >= 0) return (int32_t)((esp_timer_get_time() - en_sess_us) / 1000000);  // (no wall clock yet)
  return -1;
}

static EnCount en_minus(const EnCount &a, const EnCount &b) {
  EnCount d;
  for (int i = 0; i < EN_MODES; i++) d.mode_us[i] = a.mode_us[i] - b.mode_us[i];
  d.slept_us = a.slept_us - b.slept_us, d.wifi_us = a.wifi_us - b.wifi_us;
  d.joins = a.joins - b.joins, d.syncs = a.syncs - b.syncs, d.nonet = a.nonet - b.nonet;
  return d;
}

// The counts as of now (the radio's time still running added in): from the frame task
static EnCount en_now(int src) {
  EnCount c = en_c[src];
#if FN_WIFI
  portENTER_CRITICAL(&en_mux);
  if (en_wifi_on_us && src == en_src) c.wifi_us += esp_timer_get_time() - en_wifi_on_us;
  portEXIT_CRITICAL(&en_mux);
#endif
  return c;
}

static void en_sample(const HaloBattery &b, int64_t now) {
  if (!en_ring) return;
  EnSample &s = en_ring[en_ring_head];
  s.min = (uint16_t)((now - en_t0_us) / 60000000ll);
  s.pct = b.ok && b.present ? b.percent : -1, s.mv = b.ok ? b.mv : 0;
  s.flags = (b.ok && b.usb ? 1 : 0) | (b.ok && b.charging ? 2 : 0);
  en_ring_head = (en_ring_head + 1) % EN_SAMPLES;
  if (en_ring_n < EN_SAMPLES) en_ring_n++;
}

static void energy_wake() {  // (power.h: the screen woken — a touch, a button, motion)
  en_wakes++;
}
static void en_hist_save() {
  Preferences p;
  if (!p.begin("enhist", false)) return;
  p.putBytes("h", en_hist, sizeof en_hist), p.putUChar("n", en_hist_n), p.putUChar("i", en_hist_head);
  p.end();
  en_hist_dirty = false;
}
static void en_hist_load() {
  Preferences p;
  if (!p.begin("enhist", true)) return;
  if (p.getBytesLength("h") == sizeof en_hist) p.getBytes("h", en_hist, sizeof en_hist), en_hist_n = p.getUChar("n", 0), en_hist_head = p.getUChar("i", 0);
  p.end();
  if (en_hist_n > EN_HOURS || en_hist_head >= EN_HOURS) en_hist_n = en_hist_head = 0;
}
static void en_hist_print(const EnHour &h, int k) {
  char when[16] = "?";
  if (h.t) {
    const time_t t = h.t;
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(when, sizeof when, "%d.%m %H:%M", &tm);
  }
  LOG("energy: hour %d to %s — %d%% %u mV%s%s; on %u min, Always On %u, dark %u; asleep %u%%; wifi %u s, syncs %u (%u no net); "
      "woken %u\n", k, when, h.pct, h.mv, h.flags & 1 ? " USB" : "", h.flags & 2 ? " charging" : h.flags & 4 ? " (USB a while)" : "",
      h.on_m, h.aod_m, h.dark_m, h.slept_pc, h.wifi_s, h.syncs, h.nonet, h.wakes);
}
// The hour over: how it went, into the ring (and the journal); kept in NVS when the screen next stands still
static void en_hour_close(int64_t now, const HaloBattery &b) {
  EnHour h = {};
  int64_t m[EN_MODES] = {}, slept = 0, wifi = 0, usb_us = 0;
  uint32_t syncs = 0, nonet = 0;
  for (int src = 0; src < 2; src++) {
    const EnCount c = en_now(src), &o = en_hour_c[src];
    for (int i = 0; i < EN_MODES; i++) m[i] += c.mode_us[i] - o.mode_us[i];
    slept += c.slept_us - o.slept_us, wifi += c.wifi_us - o.wifi_us, syncs += c.syncs - o.syncs, nonet += c.nonet - o.nonet;
    if (src == EN_USB) for (int i = 0; i < EN_MODES; i++) usb_us += c.mode_us[i] - o.mode_us[i];
    en_hour_c[src] = c;
  }
  const int64_t span = now - en_hour_us;
  h.t = halo_clock_valid() ? (uint32_t)time(nullptr) : 0;
  h.pct = b.ok && b.present ? b.percent : -1, h.mv = b.ok ? b.mv : 0;
  h.flags = (b.ok && b.usb ? 1 : 0) | (b.ok && b.charging ? 2 : 0) | (usb_us > 60000000ll ? 4 : 0);
  auto mins = [](int64_t us) { return (uint8_t)min<int64_t>(255, (us + 30000000) / 60000000); };
  h.on_m = mins(m[EN_ON]), h.aod_m = mins(m[EN_AOD]), h.dark_m = mins(m[EN_DARK]);
  h.slept_pc = (uint8_t)(span > 0 ? min<int64_t>(100, slept * 100 / span) : 0);
  h.wifi_s = (uint16_t)min<int64_t>(65535, wifi / 1000000), h.syncs = (uint8_t)min<uint32_t>(255, syncs), h.nonet = (uint8_t)min<uint32_t>(255, nonet);
  h.wakes = (uint8_t)min<uint32_t>(255, en_wakes - en_hour_wakes), en_hour_wakes = en_wakes;
  en_hist[en_hist_head] = h, en_hist_head = (en_hist_head + 1) % EN_HOURS;
  if (en_hist_n < EN_HOURS) en_hist_n++;
  en_hist_dirty = true, en_hour_us = now;
  en_hist_print(h, 0);
}

// Every frame, from power_tick: mode — EN_ON / EN_AOD / EN_DARK the screen is in now (the time since the last tick
// goes to the one it was in then: woken from Always On, the sleep is Always On's)
static void energy_tick(int mode) {
  const int64_t now = esp_timer_get_time();
  const HaloBattery b = halo_battery();
  const int src = en_source(b);
  if (en_src < 0) en_src = src, en_last_us = now, en_slept_seen = halo_sleep_us();
  EnCount &c = en_c[en_src];  // (the time since the last tick — to the source it ran on)
  c.mode_us[en_mode] += now - en_last_us;
  en_mode = mode;
  const uint64_t slept = halo_sleep_us();
  c.slept_us += (int64_t)(slept - en_slept_seen);
  en_slept_seen = slept, en_last_us = now;
#if FN_WIFI
  c.joins += __atomic_exchange_n(&en_joins_n, 0, __ATOMIC_RELAXED);
  static uint16_t syncs, nonet;  // (HaloClock's own counts: what is new since the last tick)
  const uint16_t s = hclk_syncs, n = hclk_nonet;
  c.syncs += (uint16_t)(s - syncs), c.nonet += (uint16_t)(n - nonet), syncs = s, nonet = n;
#endif
  if (b.ok && src != en_src) {  // plugged in or out
    LOG("energy: %s, battery %d%% %u mV\n", src == EN_BAT ? "on battery" : "on USB", b.percent, b.mv);
    if (src == EN_BAT) en_sess = en_now(EN_BAT), en_sess_us = now, en_sess_pct = b.percent, en_sess_mv = b.mv;
    en_sample(b, now), en_sample_us = now;
  }
  const bool changed = b.ok && en_run_seen && src != en_src;
  en_src = src;
  if (b.ok) en_run_tick(src, changed, mode);
  if (b.ok && src == EN_BAT) en_bat_us = now, en_bat_pct = b.percent, en_bat_mv = b.mv;
  if (b.ok && now - en_sample_us >= EN_SAMPLE_US) en_sample(b, now), en_sample_us = now;
  if (!en_kept_ready) return;
  if (en_hour_us < 0) en_hour_us = now, en_hour_c[EN_BAT] = en_now(EN_BAT), en_hour_c[EN_USB] = en_now(EN_USB), en_hour_wakes = en_wakes;
  else if (now - en_hour_us >= EN_HOUR_US) en_hour_close(now, b);
  if (en_hist_dirty && mode != EN_ON) en_hist_save();  // (the screen still: the flash write is not seen)
}

static void en_print(const char *title, const EnCount &c) {
  int64_t all = 0;
  for (int i = 0; i < EN_MODES; i++) all += c.mode_us[i];
  if (all <= 0) return;
  const float h = all / 3.6e9f, pc = 100.0f / (float)all;
  LOG("energy: %s — %.2f h: screen on %.0f%% (%.1f min), Always On %.0f%%, dark %.0f%%; really asleep %.0f%%\n", title,
      h, c.mode_us[EN_ON] * pc, c.mode_us[EN_ON] / 6e7f, c.mode_us[EN_AOD] * pc, c.mode_us[EN_DARK] * pc, c.slept_us * pc);
  LOG("energy:   Wi-Fi radio %.1f min (%.0f%%), %lu joins; syncs %lu, of them without the network %lu\n",
      c.wifi_us / 6e7f, c.wifi_us * pc, (unsigned long)c.joins, (unsigned long)c.syncs, (unsigned long)c.nonet);
}

static void energy_report(const char *) {
  const int64_t now = esp_timer_get_time();
  const HaloBattery b = halo_battery();
  LOG("energy: battery %s%d%% %u mV%s; up %.2f h\n", b.ok && b.present ? "" : "(none) ", b.percent, b.mv,
      !b.ok ? "" : b.usb ? (b.charging ? ", on USB, charging" : ", on USB") : ", on battery", (now - en_t0_us) / 3.6e9f);
  if (en_sess_us >= 0) {  // (the battery run: from unplugged to now, or to plugged in again)
    const EnCount s = en_minus(en_now(EN_BAT), en_sess);
    const bool on = en_src == EN_BAT;
    const int pct = on ? b.percent : en_bat_pct;
    const unsigned mv = on ? b.mv : en_bat_mv;
    const float h = ((on ? now : en_bat_us) - en_sess_us) / 3.6e9f;
    char line[120] = "";
    if (h > 0.05f && en_sess_pct >= 0 && pct >= 0) {
      const float per_h = (en_sess_pct - pct) / h;
      snprintf(line, sizeof line, ": %d%% -> %d%%, %.1f%% an hour (~%.0f mA if %d mAh)", en_sess_pct, pct, per_h,
               per_h * EN_CAP_MAH / 100, EN_CAP_MAH);
    }
    LOG("energy: %s %.2f h on battery%s; %u -> %u mV (%.0f mV an hour)\n", on ? "now" : "the last run:", h, line,
        en_sess_mv, mv, h > 0.05f ? ((int)en_sess_mv - (int)mv) / h : 0.0f);
    en_print("this battery run", s);
  }
  bool run_on;
  const int32_t run = en_run_s(run_on);
  if (run < 0) LOG("energy: the face's run (kept): none yet\n");
  else
    LOG("energy: the face's run (kept): %s %ld:%02ld (unplugged %lu, seen %lu, ended %lu)\n", run_on ? "now" : "the last",
        (long)(run / 3600), (long)(run / 60 % 60), (unsigned long)en_run_u, (unsigned long)en_run_a, (unsigned long)en_run_e);
  en_print("on battery, all", en_now(EN_BAT));
  en_print("on USB, all", en_now(EN_USB));
#if FN_WIFI
  const int64_t due = hclk_due_us - now;
  LOG("energy: next sync %s%.0f min (%u failed in a row)%s\n", due > 0 ? "in " : "due, ", fabsf(due / 6e7f),
      (unsigned)hclk_fails, hclk_may && !hclk_may() ? ", waits for the screen" : "");
#endif
}

static void energy_build() {
  en_t0_us = esp_timer_get_time();
  en_run_load();
  en_hist_load();
  __sync_synchronize();
  en_kept_ready = true;
  en_ring = (EnSample *)heap_caps_calloc(EN_SAMPLES, sizeof(EnSample), MALLOC_CAP_SPIRAM);
#if FN_WIFI
  // The radio's time: from the station's start to its stop (WiFi.mode(WIFI_OFF)); a join — each connection
  WiFi.onEvent([](arduino_event_id_t e, arduino_event_info_t) {
    const int64_t t = esp_timer_get_time();
    portENTER_CRITICAL(&en_mux);
    if (e == ARDUINO_EVENT_WIFI_STA_START && !en_wifi_on_us) en_wifi_on_us = t;
    else if (e == ARDUINO_EVENT_WIFI_STA_STOP && en_wifi_on_us) en_c[en_src < 0 ? EN_USB : en_src].wifi_us += t - en_wifi_on_us, en_wifi_on_us = 0;
    portEXIT_CRITICAL(&en_mux);
    if (e == ARDUINO_EVENT_WIFI_STA_CONNECTED) __atomic_add_fetch(&en_joins_n, 1, __ATOMIC_RELAXED);
  });
#endif
  halo_command("energy", [](const char *a) {
    if (!strcmp(a, "reset")) {
      memset(en_c, 0, sizeof en_c), en_sess = {}, en_t0_us = esp_timer_get_time(), en_ring_n = en_ring_head = 0;
      en_sess_us = en_src == EN_BAT ? en_t0_us : -1;
      const HaloBattery b = halo_battery();
      en_sess_pct = b.percent, en_sess_mv = b.mv;
      en_run_u = en_run_a = en_run_e = 0, en_run_seen = false, en_run_save(true);  // (the kept run and hours too)
      en_hist_n = en_hist_head = 0, en_hist_save(), en_hour_us = -1;
      LOG("energy: reset (the kept run and hours too)\n");
    } else if (!strncmp(a, "hist", 4)) {  // energy hist — the kept hours, oldest first; energy hist clear
      if (strstr(a, "clear")) {
        en_hist_n = en_hist_head = 0, en_hist_save();
        LOG("energy: hours cleared\n");
        return;
      }
      if (strstr(a, "now")) return en_hour_close(esp_timer_get_time(), halo_battery());  // (kept at the next still screen)
      LOG("energy: %d hours kept (each: its end, the battery then, how the hour went)\n", en_hist_n);
      for (int k = 0; k < en_hist_n; k++) en_hist_print(en_hist[(en_hist_head - en_hist_n + k + EN_HOURS) % EN_HOURS], k + 1);
    } else if (!strcmp(a, "log")) {
      LOG("energy: %d samples (min since start, %%, mV, U — on USB, C — charging)\n", en_ring_n);
      for (int i = 0; i < en_ring_n; i++) {
        const EnSample &s = en_ring[(en_ring_head - en_ring_n + i + EN_SAMPLES) % EN_SAMPLES];
        LOG("energy: %u %d %u %s%s\n", s.min, s.pct, s.mv, s.flags & 1 ? "U" : "", s.flags & 2 ? "C" : "");
      }
    } else {
      energy_report(a);
    }
  });
}
#else
static void energy_tick(int) {}
static void energy_build() {}
static int32_t en_run_s(bool &on) {  // (the editor: the board on USB, its last run not known)
  on = false;
  return -1;
}
static void energy_wake() {}
#endif
