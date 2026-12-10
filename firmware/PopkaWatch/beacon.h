// beacon.h — the watch says "I am here" over Bluetooth all the time (the editor: System → App → Presence; the 2.06
// only — the passport's "beacon"). 3 Dec 2026, the user: "a mode that broadcasts all the time — the trackers in the
// rooms (ESPresense) know where I am at a walking pace, the phone connects at once — but sparingly; a real switch to
// pick the mode for the task". Tried and measured in experiments/BeaconLab, every number in boards/amoled206/beacon.md.
//
// FN_BEACON 1 — Saver: between the visits to the phone (wxble.h) only the Bluetooth controller runs (no NimBLE host:
// the advertising is set by raw HCI commands — ~35 KB of internal memory, a start in a fraction of a second), in its
// modem sleep on the chip's slow RC clock, so the main crystal is off in the sleep: ~+0.5 mA at a packet a second,
// ~+1.4 mA at four. The port's sleep lets the controller wake the chip for each packet (halo_power.cpp, "the radio
// alive through the sleep"). Not connectable: the phone keeps a pending connection to this very address and would
// come at every packet. For a visit the beacon steps aside (bcn_pause — wxble.h starts its own Bluetooth, the board is
// held awake) and comes back after it (bcn_resume): a gap of a few seconds for the trackers.
//
// The packet (what experiments/BeaconRx reads): flags, the name "PopkaWatch", the manufacturer's data FF FF 'P' 'B' +
// the mode, a counter, the battery's mV, the interval in ms, % of the last 10 s asleep, the vacuum's status and its
// version (vacuum.h: the room's hub takes a newer one — receiver.h) — renewed every 10 s and at once on a new status.
// The other way: the Vacuum screen opened — 1.5 s of listening for the hub's packet (FF FF 'P' 'H', status, version).
// The rate: BCN_FAST_MS while the watch moves (and BCN_HOLD_S after), BCN_SLOW_MS lying still.
// Commands: beacon — the state; beacon off | on — for trials (till the restart); beacon ms N — a fixed interval (0 —
// by motion again); beacon fresh N, beacon loop on | off, beacon race on | off — the trial of the lock through the sleep.
#pragma once

#if defined(FN_BEACON) && FN_BEACON && defined(FN_WXBLE) && FN_WXBLE && defined(HALO_BOARD_AMOLED206) && !defined(__EMSCRIPTEN__)
#include <esp_bt.h>

#define BCN_FAST_MS 250   // moving: four packets a second (a room's tracker follows a walk)
#define BCN_SLOW_MS 1000  // lying still
#define BCN_HOLD_S 90     // fast this long after the last motion (steps are read once a minute in Always On)
#define BCN_KB 36         // the controller's internal memory (given back for a visit)

void hp_radio_alive(bool on, bool xtal = true);  // the port: the sleep keeps the radio alive (and the main crystal on)
void hp_radio_stats(uint32_t *wakes, uint32_t *rejects, uint32_t *spins);
void hp_radio_clock(bool rc);                    // the port: the sleep's clock is the slow RC oscillator (the controller's own)
uint16_t hp_vlog_last();                         // the port: the battery's voltage as the sleep last read it

static volatile bool bcn_up;       // the controller is ours and advertising
static volatile bool bcn_want = true;  // (beacon off — for trials)
static volatile int bcn_paused;    // a visit holds the air
static volatile uint16_t bcn_ms = BCN_FAST_MS, bcn_ms_want = BCN_FAST_MS;
static uint16_t bcn_fixed_ms;      // beacon ms N (0 — by motion)
static SemaphoreHandle_t bcn_hci, bcn_lock;
static volatile uint8_t bcn_status;
static volatile bool bcn_quiet;    // the answer to a command nobody waits for
static uint16_t bcn_seq;
static uint32_t bcn_fresh_ms, bcn_starts;
static uint64_t bcn_slept_at;
static uint8_t bcn_slept;
static int64_t bcn_moved_us;
static volatile uint8_t bcn_ver;   // the vacuum's version the packet carries
static volatile bool bcn_scan;     // listening for the room's hub (the Vacuum screen just opened)
static uint32_t bcn_scan_ms, bcn_scans, bcn_hub_n;
static volatile uint16_t bcn_mv;  // the battery, read in loop() (no I2C from the sleep's side)

static void bcn_can_send() {}
static int bcn_recv(uint8_t *d, uint16_t n) {
  if (n >= 7 && d[0] == 0x04 && d[1] == 0x0E) {  // Command Complete
    bcn_status = d[6];
    if (!bcn_quiet) xSemaphoreGive(bcn_hci);
    bcn_quiet = false;
  }
#if HAS_VACUUM
  // LE Advertising Report while listening: the room's hub (receiver.h) — FF FF 'P' 'H', the vacuum's status, its version
  if (n >= 14 && d[0] == 0x04 && d[1] == 0x3E && d[3] == 0x02) {
    const uint8_t *p = d + 5, *end = d + n;
    for (int k = 0; k < d[4] && p + 9 <= end; k++) {
      const uint8_t len = p[8], *ad = p + 9;
      if (ad + len + 1 > end) break;
      for (int i = 0; i + 1 < len;) {
        const uint8_t l = ad[i];
        if (!l || i + 1 + l > len) break;
        if (ad[i + 1] == 0xFF && l >= 7 && ad[i + 2] == 0xFF && ad[i + 3] == 0xFF && ad[i + 4] == 'P' && ad[i + 5] == 'H')
          bcn_hub_n = bcn_hub_n + 1, vc_hear(ad[i + 6], ad[i + 7]);
        i += l + 1;
      }
      p = ad + len + 1;
    }
  }
#endif
  return 0;
}
static esp_vhci_host_callback_t bcn_cb = {bcn_can_send, bcn_recv};

static bool bcn_send(uint16_t op, const uint8_t *par, int n, bool wait = true) {
  static uint8_t buf[40];
  buf[0] = 0x01, buf[1] = op & 0xFF, buf[2] = op >> 8, buf[3] = n;
  if (n) memcpy(buf + 4, par, n);
  for (int i = 0; i < 100 && !esp_vhci_host_check_send_available(); i++) vTaskDelay(1);
  if (!esp_vhci_host_check_send_available()) return false;
  bcn_quiet = !wait;
  if (wait) xSemaphoreTake(bcn_hci, 0);
  esp_vhci_host_send_packet(buf, n + 4);
  if (!wait) return true;
  if (xSemaphoreTake(bcn_hci, pdMS_TO_TICKS(400)) != pdTRUE) return LOG("beacon: no answer to HCI %04x\n", op), false;
  if (bcn_status) LOG("beacon: HCI %04x status %02x\n", op, bcn_status);
  return bcn_status == 0;
}

static int bcn_data(uint8_t *p) {  // (LE Set Advertising Data's parameters: the length, 31 bytes)
  const uint16_t mv = hp_vlog_last() ? hp_vlog_last() : bcn_mv, it = bcn_ms;
  uint8_t *d = p + 1;
  memset(p, 0, 32);
  *d++ = 2, *d++ = 0x01, *d++ = 0x06;
  *d++ = 11, *d++ = 0x09, memcpy(d, "PopkaWatch", 10), d += 10;
  *d++ = 15, *d++ = 0xFF, *d++ = 0xFF, *d++ = 0xFF, *d++ = 'P', *d++ = 'B';
  *d++ = FN_BEACON, *d++ = bcn_seq & 0xFF, *d++ = bcn_seq >> 8, *d++ = mv & 0xFF, *d++ = mv >> 8, *d++ = it & 0xFF, *d++ = it >> 8;
  *d++ = bcn_slept;
#if HAS_VACUUM  // (the house's vacuum: its status and version — the room's hub takes a newer one; 31 bytes, full)
  *d++ = vs.st, *d++ = bcn_ver = vc_ver;
#else
  *d++ = 0xFF, *d++ = 0;
#endif
  p[0] = d - p - 1;
  return 32;
}

static bool bcn_adv(uint16_t ms) {  // the packets every ms (the controller is up)
  const uint16_t u = (uint16_t)(ms * 8 / 5);  // units of 0.625 ms
  const uint8_t par[15] = {(uint8_t)(u & 0xFF), (uint8_t)(u >> 8), (uint8_t)(u & 0xFF), (uint8_t)(u >> 8),
                           0x03 /* not connectable */, 0x00 /* the public address */, 0, 0, 0, 0, 0, 0, 0, 0x07, 0};
  uint8_t data[32];
  const uint8_t on = 1;
  bcn_ms = ms;
  return bcn_send(0x2006, par, 15) && bcn_send(0x2008, data, bcn_data(data)) && bcn_send(0x200A, &on, 1);
}

static void bcn_stop() {
  if (!bcn_up) return;
  hp_radio_alive(false);
  bcn_up = false, bcn_scan = false;
  const uint8_t off = 0;
  bcn_send(0x200A, &off, 1);
  esp_bt_controller_disable();
  esp_bt_controller_deinit();
}

static bool bcn_start() {
  if (bcn_up) return true;
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE) return false;  // (somebody's Bluetooth is up)
  const uint32_t t0 = millis();
  hp_radio_clock(true);  // (before the controller: it measures this clock once, at its start)
  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  cfg.sleep_mode = ESP_BT_SLEEP_MODE_1, cfg.sleep_clock = ESP_BT_SLEEP_CLOCK_RTC_SLOW;
  esp_err_t e = esp_bt_controller_init(&cfg);
  if (e == ESP_OK) e = esp_bt_controller_enable(ESP_BT_MODE_BLE);
  if (e != ESP_OK) return LOG("beacon: the controller did not start (%s)\n", esp_err_to_name(e)), esp_bt_controller_deinit(), false;
  esp_vhci_host_register_callback(&bcn_cb);
  esp_bt_sleep_enable();
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_N0);
  esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, ESP_PWR_LVL_N0);
  bcn_seq++;
  const bool ok = bcn_send(0x0C03, nullptr, 0) && bcn_adv(bcn_ms_want);  // Reset, the packets
  bcn_up = true, bcn_fresh_ms = millis(), bcn_slept_at = halo_sleep_us(), bcn_starts++;
  hp_radio_alive(true, false);
  if (!ok || bcn_starts == 1)
    LOG("beacon: on — every %d ms%s, in %lu ms; internal %u KB free\n", bcn_ms, ok ? "" : " (HCI FAILED)",
        (unsigned long)(millis() - t0), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
  return ok;
}

// The packet's fresh numbers every 10 s, and a new rate (bcn_lock is held). true — a command went to the controller
static uint32_t bcn_fresh_every = 10000;  // (beacon fresh N — for trials)
static bool bcn_work() {
  const uint32_t now = millis();
  if (bcn_ms_want != bcn_ms) {  // (the rate: the advertising off, its new interval, on again)
    const uint8_t off = 0;
    bcn_send(0x200A, &off, 1), bcn_adv(bcn_ms_want);
    return true;
  }
#if HAS_VACUUM
  // The Vacuum screen just opened: 1.5 s of listening for the room's hub — it may hold a newer status (started there).
  // Only here, the screen on: the chip does not sleep while it listens (halo_radio_busy)
  if (vc_opened_ms && !bcn_scan && now - vc_opened_ms < 1000) {
    const uint8_t par[7] = {0, 0x60, 0, 0x60, 0, 0, 0}, en[2] = {1, 0};  // passive, 60 ms of every 60
    vc_opened_ms = 0;
    if (bcn_send(0x200B, par, 7) && bcn_send(0x200C, en, 2)) bcn_scan = true, bcn_scan_ms = now, bcn_scans++;
    return true;
  }
  if (bcn_scan && now - bcn_scan_ms > 1500) {
    const uint8_t off[2] = {0, 0};
    bcn_send(0x200C, off, 2), bcn_scan = false;
    return true;
  }
  const bool fresh = bcn_ver != vc_ver;  // (the vacuum's status changed here: the packet says so at once)
#else
  const bool fresh = false;
#endif
  if ((fresh || now - bcn_fresh_ms >= bcn_fresh_every) && esp_vhci_host_check_send_available()) {
    const uint64_t s = halo_sleep_us();
    // (the vacuum's status changed twice in one millisecond: no division by zero — 9 Dec 2026, the firmware's review)
    bcn_slept = (uint8_t)constrain((int)((s - bcn_slept_at) / ((uint64_t)max<uint32_t>(1, now - bcn_fresh_ms) * 10)), 0, 100);
    bcn_slept_at = s, bcn_fresh_ms = now, bcn_seq++;
    static uint8_t data[32];
    bcn_send(0x2008, data, bcn_data(data), false);
    return true;
  }
  return false;
}

// The port's sleep asks before every sleep and after every radio wake-up: is the controller still at work? (Core 0,
// no I2C from here: the sleep holds the bus.) "Not busy" KEEPS bcn_lock through the chip's sleep — halo_radio_slept
// gives it back: nobody talks to the controller while the chip goes to sleep. 4 Dec 2026, after 3 hours on a wrist the
// watch was reset by the task watchdog twice; the core dump: loop() (core 1) in esp_vhci_host_send_packet — the
// packet's fresh numbers — the sleep's task just back from a sleep, the controller's task spinning for ever in
// btdm_sleep_clock_sync. The command had come between "the controller sleeps" and the chip's sleep
static volatile bool bcn_held, bcn_race;  // bcn_race (beacon race on) — the old way, to see the fault again
static volatile bool bcn_loop_only;       // (beacon loop on — trials: the commands go from loop() alone, core 1)
extern "C" bool halo_radio_busy() {
  if (!bcn_up) return false;
  if (xSemaphoreTake(bcn_lock, 0) != pdTRUE) return true;  // (being started or stopped, or loop() talks to it)
  const bool busy = !bcn_up || (!bcn_loop_only && bcn_work()) || bcn_scan || !esp_bt_controller_is_sleeping();  // (bcn_work ends the listening)
  if (busy || bcn_race) xSemaphoreGive(bcn_lock);
  else bcn_held = true;
  return busy;
}
extern "C" void halo_radio_slept() {
  if (bcn_held) bcn_held = false, xSemaphoreGive(bcn_lock);
}

// A visit to the phone (wxble.h's task): the air is its own from pause to resume
static void bcn_pause() {
  xSemaphoreTake(bcn_lock, portMAX_DELAY);
  bcn_paused = bcn_paused + 1;
  bcn_stop();
  xSemaphoreGive(bcn_lock);
}
static void bcn_resume() {
  xSemaphoreTake(bcn_lock, portMAX_DELAY);
  if (bcn_paused) bcn_paused = bcn_paused - 1;
  if (!bcn_paused && bcn_want) bcn_start();
  xSemaphoreGive(bcn_lock);
}
static int bcn_kb() {  // the internal memory a pause gives back (a visit's room is counted with it)
  return bcn_up ? BCN_KB : 0;
}
static void bcn_begin() {
  bcn_hci = xSemaphoreCreateBinary(), bcn_lock = xSemaphoreCreateMutex();
  bcn_moved_us = esp_timer_get_time();
  halo_command("beacon", [](const char *a) {
    if (!strcmp(a, "off") || !strcmp(a, "on")) {
      bcn_want = a[1] == 'n';
      xSemaphoreTake(bcn_lock, portMAX_DELAY);
      if (!bcn_want) bcn_stop();
      else if (!bcn_paused) bcn_start();
      xSemaphoreGive(bcn_lock);
    } else if (!strncmp(a, "ms", 2)) {
      bcn_fixed_ms = atoi(a + 2) ? constrain(atoi(a + 2), 20, 10000) : 0;
    } else if (!strncmp(a, "fresh", 5)) {  // (trials: the packet's numbers every N ms — a command to the controller each)
      bcn_fresh_every = atoi(a + 5) ? constrain(atoi(a + 5), 10, 60000) : 10000;
      LOG("beacon: the packet renewed every %lu ms\n", (unsigned long)bcn_fresh_every);
    } else if (!strncmp(a, "loop", 4)) {  // (trials: the sleep's task sends nothing — every command comes from core 1)
      bcn_loop_only = strstr(a, "on") != nullptr;
      LOG("beacon: commands from loop() %s\n", bcn_loop_only ? "alone" : "and from the sleep's task");
    } else if (!strncmp(a, "race", 4)) {  // (trials: the lock NOT held through the sleep — the fault of 4 Dec 2026)
      bcn_race = strstr(a, "on") != nullptr;
      LOG("beacon: the lock through the sleep %s\n", bcn_race ? "NOT held (the old way)" : "held");
    }
    uint32_t w, r, s;
    hp_radio_stats(&w, &r, &s);
    LOG("beacon: mode %d, %s%s, every %d ms (%s), %lu starts; asleep %d%% of the last 10 s; radio wake-ups %lu, refused %lu, "
        "waited %lu; the hub: listened %lu times, %lu packets, vacuum version %u; internal %u KB free\n", FN_BEACON, bcn_up ? "on the air" : "off", bcn_paused ? " (a visit)" : "", bcn_ms,
        bcn_fixed_ms ? "fixed" : "by motion", (unsigned long)bcn_starts, bcn_slept, (unsigned long)w, (unsigned long)r,
        (unsigned long)s, (unsigned long)bcn_scans, (unsigned long)bcn_hub_n, (unsigned)bcn_ver,
        (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
  });
}
static void bcn_tick() {  // loop()
  static uint32_t at;
  if (!at) at = millis() + 1500;  // (a moment after the first frames, before the start's visit)
  if (at != 1 && (int32_t)(millis() - at) >= 0) at = 1, bcn_resume();
  // Moved: the motion sensor's count or today's steps changed. A firmware whose motion sensor is off (no Raise, no
  // Steps, no When still) never learns it — the fast rate stays
  static uint32_t seen, steps;
  static bool known;
  static uint32_t mv_at;
  if (millis() - mv_at > 5000) mv_at = millis(), bcn_mv = halo_battery().mv;
  const int64_t now = esp_timer_get_time();
  if (halo_motion_count() != seen) seen = halo_motion_count(), bcn_moved_us = now, known = true;
#if HAS_STEPS
  if (fc_steps != steps) steps = fc_steps, bcn_moved_us = now, known = true;
#endif
  bcn_ms_want = bcn_fixed_ms ? bcn_fixed_ms : !known || now - bcn_moved_us < BCN_HOLD_S * 1000000ll ? BCN_FAST_MS : BCN_SLOW_MS;
  // (awake, or "asleep" on the cable, nobody asks halo_radio_busy — the real sleep does: the rate and the packet's
  // numbers are looked after from here too. Only with the lock: never while the chip goes to sleep)
  if (bcn_up && xSemaphoreTake(bcn_lock, 0) == pdTRUE) {
    if (bcn_up) bcn_work();
    xSemaphoreGive(bcn_lock);
  }
}
#else
static inline void bcn_begin() {}
static inline void bcn_tick() {}
static inline void bcn_pause() {}
static inline void bcn_resume() {}
static inline int bcn_kb() { return 0; }
#endif
