// bt.h — Bluetooth (the editor: Functions → Bluetooth). On — the watch shows itself over Bluetooth Low Energy under
// its name, PopkaWatch: a phone sees it (in an app such as nRF Connect or LightBlue; iOS's own Bluetooth settings list
// only devices it has a use for). Off — advertising stops; with FN_BT the stack still sits in the firmware (compile-time
// memory), but the shade tile can turn discoverable advertising on and off at run time.
//
// Honest limits today (no classic BR/EDR profiles here):
//   • No A2DP / AVRCP — no phone-media audio sink, no play/pause transport from the phone.
//   • No BLE time / location / weather sync from a companion — time and weather still need Wi-Fi (FN_WIFI / HaloClock /
//     wxfetch) or the computer's `time` command after Flash.
//   • What works: BLE GAP advertising as a generic watch (appearance 0x00C0), discoverable while the shade tile is on.
// It starts a moment after the first frames (bt_tick, from loop): the panel's buffers are in internal memory by then.
#pragma once

// One at a time with Wi-Fi: Bluetooth keeps ~71 KB of internal memory (NimBLE, the core keeps it internal), Wi-Fi needs
// ~65 KB to start, and next to the panel's buffers there are 103 KB free — both on crashed at the first frame (the
// editor and studio.py turn the other one off)
#if FN_BT && FN_WIFI
#error "Bluetooth and Wi-Fi don't fit in internal memory together: turn one of them off"
#endif

#if FN_BT && !defined(__EMSCRIPTEN__)
#include <BLEDevice.h>

static uint32_t bt_at;       // when to start (ms); 0 — idle / already decided
static bool bt_ready;        // stack inited
static bool bt_want = true;  // shade / commands: discoverable advertising wanted

static void bt_apply() {
  if (!bt_ready) return;
  if (bt_want) BLEDevice::startAdvertising();
  else BLEDevice::stopAdvertising();
  LOG("bt: %s\n", bt_want ? "on (discoverable)" : "off");
}

static void bt_begin() {
  bt_want = true;
  bt_at = millis() + 1500;
}

static bool bt_is_on() { return bt_want; }

static void bt_set(bool on) {
  bt_want = on;
  if (!on) {
    bt_at = 0;  // cancel a pending first start — leave the radio alone until wanted again
    bt_apply();
    return;
  }
  if (bt_ready) {
    bt_apply();
  } else if (!bt_at) {
    bt_at = millis() + 200;
  }
}

static void bt_toggle() { bt_set(!bt_want); }

static void bt_tick() {
  if (!bt_at || (int32_t)(millis() - bt_at) < 0) return;
  bt_at = 0;
  if (!bt_want) return;  // stayed off before the first init — keep ~71 KB free until turned on
  const unsigned before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  BLEDevice::init("PopkaWatch");
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->setAppearance(0x00C0);  // a watch (Bluetooth's appearance list: 0x00C0 — generic watch)
  adv->setScanResponse(true);
  bt_ready = true;
  BLEDevice::startAdvertising();
  LOG("bt: on, PopkaWatch, free internal %u -> %u KB (largest %u KB)\n", before,
      (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
      (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024));
}
#else
// Editor page (or FN_BT off): shade mirrors Functions → Bluetooth via `shade bt on|off`
#ifdef __EMSCRIPTEN__
static bool bt_want;
static void bt_begin() { bt_want = false; }
static void bt_tick() {}
static bool bt_is_on() { return bt_want; }
static void bt_set(bool on) { bt_want = on; }
static void bt_toggle() { bt_want = !bt_want; }
#else
static inline void bt_begin() {}
static inline void bt_tick() {}
static inline bool bt_is_on() { return false; }
static inline void bt_set(bool) {}
static inline void bt_toggle() {}
#endif
#endif
