// receiver.h — this board is a room's receiver (the editor: System → Receiver, a room picked; the passport's
// "receiver" — the square 4B). 4 Dec 2026, the user: "instead of the C6 — a station for the living room: the 4B on the
// wall by my desk takes the watch's signal; there is a signal — I am home, in the living room; Nastya — Offline".
//
// The watch (the 2.06 in Saver, beacon.h) says "I am here" 1–4 times a second: the name "PopkaWatch" and the
// manufacturer's data FF FF 'P' 'B' + the mode, a counter, the battery's mV, the interval, % asleep. Here only the
// Bluetooth controller runs (no host: the scan is set by raw HCI commands, as the beacon's advertising is — ~40 KB of
// internal memory beside Wi-Fi), listening passively; nothing is sent, nothing is paired: any packet with that mark is
// "the watch" — the first person of the Presence layer (presence.h). One watch and one receiver for now: heard within
// RX_AWAY_S — home, in this board's room; silent longer — Away. The second person has no tracker: Offline.
//
// The house's vacuum (vacuum.h) is kept in step both ways: the watch's packet carries its status and version — a newer
// one is taken here at once; the hub advertises its own (FF FF 'P' 'H') — the watch listens when its Vacuum screen opens.
//
// Commands: rx — the state (packets, the last one's age and strength, the watch's address and battery);
// rx scan I W — the scan's interval and window in ms (trials: Wi-Fi shares the radio).
// rx stop | go — the receiver off and on; rx gap off | on — the controller's memory beside the display's gap or in it.
#pragma once

#if defined(FN_RECEIVER) && FN_RECEIVER && !defined(__EMSCRIPTEN__)
#include <esp_bt.h>
#include <esp32-hal-bt.h>

// Arduino's start gives the Bluetooth controller's memory away for good unless the sketch says it uses Bluetooth (a
// firmware with the BLE library says so by itself; this one has only the controller). 4 Dec 2026, the first Load:
// without this the controller's start hung the 4B with interrupts off — deaf to commands and to a reset over USB,
// then "reset: INT WATCHDOG" every start
extern "C" bool btInUse(void) { return true; }

#define RX_AWAY_S 40     // silent this long — away (a visit to the phone is a gap of ~3–5 s; lying still — a packet a second)
#define RX_NEED_KB 56    // internal memory to start the controller with (it takes ~40)

static volatile int64_t rx_last_us = -1;  // the last packet of the watch
static volatile uint32_t rx_n, rx_all;    // the watch's packets; every advertising report heard
static volatile int8_t rx_rssi;
static volatile uint16_t rx_mv, rx_itvl, rx_seq;
static volatile uint8_t rx_slept, rx_mode;
static uint8_t rx_mac[6];
static bool rx_up;
static uint16_t rx_int_ms = 100, rx_win_ms = 70;
static SemaphoreHandle_t rx_hci;
static volatile uint8_t rx_status;

static void rx_can_send() {}
static int rx_recv(uint8_t *d, uint16_t n) {  // (the controller's task: no LOG, no waits)
  if (n >= 7 && d[0] == 0x04 && d[1] == 0x0E) return rx_status = d[6], xSemaphoreGive(rx_hci), 0;  // Command Complete
  if (n < 14 || d[0] != 0x04 || d[1] != 0x3E || d[3] != 0x02) return 0;                               // LE Advertising Report
  const uint8_t *p = d + 5, *end = d + n;
  for (int k = 0; k < d[4] && p + 9 <= end; k++) {
    const uint8_t *mac = p + 2, len = p[8], *ad = p + 9;
    if (ad + len + 1 > end) break;
    rx_all = rx_all + 1;
    for (int i = 0; i + 1 < len;) {  // the packet's parts: length, type, data
      const uint8_t l = ad[i], t = ad[i + 1];
      if (!l || i + 1 + l > len) break;
      if (t == 0xFF && l >= 13 && ad[i + 2] == 0xFF && ad[i + 3] == 0xFF && ad[i + 4] == 'P' && ad[i + 5] == 'B') {
        const uint8_t *b = ad + i + 6;
        rx_mode = b[0], rx_seq = b[1] | b[2] << 8, rx_mv = b[3] | b[4] << 8, rx_itvl = b[5] | b[6] << 8, rx_slept = b[7];
        rx_rssi = (int8_t)ad[len], memcpy(rx_mac, mac, 6);
        rx_n = rx_n + 1, rx_last_us = esp_timer_get_time();
#if HAS_VACUUM
        if (l >= 15) vc_hear(b[8], b[9]);  // (the watch's vacuum status, its version: a newer one is taken — vacuum.h)
#endif
      }
      i += l + 1;
    }
    p = ad + len + 1;
  }
  return 0;
}
static esp_vhci_host_callback_t rx_cb = {rx_can_send, rx_recv};

static bool rx_send(uint16_t op, const uint8_t *par, int n) {
  static uint8_t buf[40];
  buf[0] = 0x01, buf[1] = op & 0xFF, buf[2] = op >> 8, buf[3] = n;
  if (n) memcpy(buf + 4, par, n);
  for (int i = 0; i < 100 && !esp_vhci_host_check_send_available(); i++) vTaskDelay(1);
  if (!esp_vhci_host_check_send_available()) return false;
  xSemaphoreTake(rx_hci, 0);
  esp_vhci_host_send_packet(buf, n + 4);
  if (xSemaphoreTake(rx_hci, pdMS_TO_TICKS(400)) != pdTRUE) return LOG("rx: no answer to HCI %04x\n", op), false;
  if (rx_status) LOG("rx: HCI %04x status %02x\n", op, rx_status);
  return rx_status == 0;
}
static bool rx_scan(bool on) {  // passive, every packet told (no filter of repeats: each one is "still here")
  const uint16_t i = rx_int_ms * 8 / 5, w = rx_win_ms * 8 / 5;  // units of 0.625 ms
  const uint8_t par[7] = {0, (uint8_t)(i & 0xFF), (uint8_t)(i >> 8), (uint8_t)(w & 0xFF), (uint8_t)(w >> 8), 0, 0}, en[2] = {on, 0}, off[2] = {0, 0};
  rx_send(0x200C, off, 2);
  return !on || (rx_send(0x200B, par, 7) && rx_send(0x200C, en, 2));
}
// The hub says the house's vacuum status itself — the watch listens for it when its Vacuum screen opens (beacon.h):
// flags, the name "PopkaHub", FF FF 'P' 'H', the status, its version; every 100 ms (the board is on the mains)
static uint8_t rx_ver_sent;
static uint32_t rx_starts;
static volatile bool rx_hold;  // (rx stop / rx go — trials: the receiver off)
static bool rx_keep_gap = true;  // (rx gap off — trials: the controller where the heap puts it)
static bool rx_adv_data() {
#if HAS_VACUUM
  const uint8_t st = vs.st, ver = vc_ver;
#else
  const uint8_t st = 0xFF, ver = 0;
#endif
  uint8_t p[32] = {21, 2, 0x01, 0x06, 9, 0x09, 'P', 'o', 'p', 'k', 'a', 'H', 'u', 'b', 7, 0xFF, 0xFF, 0xFF, 'P', 'H', st, ver};
  rx_ver_sent = ver;
  return rx_send(0x2008, p, 32);
}
static bool rx_adv() {
  const uint8_t par[15] = {0xA0, 0, 0xA0, 0, 0x03 /* not connectable */, 0, 0, 0, 0, 0, 0, 0, 0, 0x07, 0}, on = 1;
  return rx_send(0x2006, par, 15) && rx_adv_data() && rx_send(0x200A, &on, 1);
}
static bool rx_start() {
  const unsigned fr = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  if (fr < RX_NEED_KB) return LOG("rx: not started — internal %u KB free, needs %d\n", fr, RX_NEED_KB), false;
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE) return false;
  // The biggest free piece of internal memory on the 4B is the gap its display keeps beside the LCD's bounce buffers
  // (halo_lcd4b_display.cpp: "in a block the processors go before DMA"). The controller's memory landed right there and,
  // read and written all the time, held the LCD's DMA: thin dark lines across the picture, the image jumping (4 Dec
  // 2026, the user's photo). So that piece is held while the controller takes its memory — it goes elsewhere
  const size_t big = heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  void *hold = rx_keep_gap ? heap_caps_malloc(big > 512 ? big - 256 : big, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL) : nullptr;
  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  esp_err_t e = esp_bt_controller_init(&cfg);
  if (e == ESP_OK) e = esp_bt_controller_enable(ESP_BT_MODE_BLE);
  LOG("rx: the display's gap %s — %u KB at %p; the controller %s\n", hold ? "held" : "NOT held", (unsigned)(big / 1024), hold,
      e == ESP_OK ? "started beside it" : "did not fit");
  free(hold);
  if (e != ESP_OK) return LOG("rx: the controller did not start (%s)\n", esp_err_to_name(e)), esp_bt_controller_deinit(), false;
  esp_vhci_host_register_callback(&rx_cb);
  const bool ok = rx_send(0x0C03, nullptr, 0) && rx_scan(true) && rx_adv();
  rx_up = true;
  if (ok && rx_starts++) return true;  // (back after a sync: no line every time)
  LOG("rx: listening%s — every %d ms for %d; internal %u -> %u KB free\n", ok ? "" : " (HCI FAILED)", rx_int_ms, rx_win_ms, fr,
      (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
  return ok;
}
static void rx_stop() {  // (Wi-Fi's sync needs the memory: the controller steps aside — rx_tick)
  if (!rx_up) return;
  const uint8_t off[2] = {0, 0};
  rx_send(0x200C, off, 2), rx_send(0x200A, off, 1);
  rx_up = false;
  esp_bt_controller_disable();
  esp_bt_controller_deinit();
}
static inline bool rx_home() {  // the watch is heard
  return rx_last_us >= 0 && esp_timer_get_time() - rx_last_us < RX_AWAY_S * 1000000ll;
}
static void rx_begin() {
  rx_hci = xSemaphoreCreateBinary();
#if HAS_PRESENCE
  // (nobody known yet: both away without a move; the second has no tracker — Offline; the layer's demo off)
  for (int k = 0; k < 2; k++) pr_p[k].from = pr_p[k].to = PR_AWAY, strcpy(pr_p[k].since, "--:--");
  pr_off[1] = true, pr_demo_cmd = 0;
#endif
  halo_command("rx", [](const char *a) {
    int i, w;
    if (strstr(a, "gap")) rx_keep_gap = !strstr(a, "off"), rx_stop();  // (starts again by rx_tick)
    if (strstr(a, "stop")) rx_stop(), rx_hold = true;
    if (strstr(a, "go")) rx_hold = false;
    if (sscanf(a, " scan %d %d", &i, &w) == 2 && i >= 10 && w >= 5 && w <= i) {
      rx_int_ms = i, rx_win_ms = w;
      if (rx_up) rx_scan(true);
    }
    const float age = rx_last_us < 0 ? -1 : (esp_timer_get_time() - rx_last_us) / 1e6f;
    LOG("rx: room %d, %s; the watch %s — %lu packets (of %lu heard), the last %.1f s ago, %d dBm, %02x:%02x:%02x:%02x:%02x:%02x, "
        "%u mV, every %u ms, asleep %u%%, counter %u; scan %d/%d ms; vacuum version %u told; %lu starts; internal %u KB free\n", FN_RECEIVER, rx_up ? "listening" : "NOT listening",
        rx_home() ? "HOME" : "away", (unsigned long)rx_n, (unsigned long)rx_all, age, rx_rssi, rx_mac[5], rx_mac[4], rx_mac[3], rx_mac[2],
        rx_mac[1], rx_mac[0], rx_mv, rx_itvl, rx_slept, rx_seq, rx_int_ms, rx_win_ms, (unsigned)rx_ver_sent, (unsigned long)rx_starts,
        (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
  });
}
static void rx_tick() {  // loop()
  static uint32_t at, try_at;
  if (!at) at = millis() + 6000;  // (after the first frames and Wi-Fi's first sync)
#if FN_WIFI
  // Wi-Fi is on only for a sync (the time, the weather: ~5 s every 15–30 minutes) and needs ~40 KB of internal memory
  // — with the controller's ~35 beside it 4 KB were left (4 Dec 2026, "lowest ever 4 KB"). So for the sync the
  // receiver steps aside and comes back 3 s after it: a gap of ~10 s, well inside RX_AWAY_S
  if (hclk_busy) rx_stop(), at = millis() + 3000;
#endif
  if (!rx_up && !rx_hold && (int32_t)(millis() - at) >= 0 && (int32_t)(millis() - try_at) >= 0) try_at = rx_start() ? millis() : millis() + 15000;
#if HAS_VACUUM
  if (rx_up && rx_ver_sent != vc_ver) rx_adv_data();  // (the status changed — here or heard from the watch)
#endif
#if HAS_PRESENCE
  pr_set(0, rx_home() ? FN_RECEIVER - 1 : PR_AWAY);  // (FN_RECEIVER: 1 bedroom, 2 kitchen, 3 living room)
#endif
}
#else
static inline void rx_begin() {}
static inline void rx_tick() {}
#endif
