// bt.h — Bluetooth Low Energy for PopkaWatch (Functions → Bluetooth).
//
// What this module does with FN_BT (honest, ESP32-S3 NimBLE + iPhone):
//   • Advertise as PopkaWatch (appearance watch) + HID Consumer Control + Sync GATT.
//   • Pair / bond (Just Works) so iOS Settings → Bluetooth can list it as an input device (HID path).
//   • GATT Sync (companion / nRF Connect / LightBlue): push Time, Location, Weather onto the watch.
//   • HID media keys → phone (play/pause, next, prev, vol ±). Not A2DP — no audio sink / Now Playing.
//   • Runtime shade on/off still starts/stops advertising; stack stays in the binary when FN_BT=1.
//
// What it cannot do on this stack + iPhone:
//   • Classic A2DP/AVRCP audio (no BR/EDR profiles here; XOR RAM with Wi‑Fi already).
//   • Pull time/location/weather from iOS with zero companion — iPhone does not expose CTS/GPS/weather as a
//     GATT server to random peripherals. A companion (or nRF Connect writes) must push Sync chars.
//   • Appear in iOS Settings from Sync-only BLE (no HID). HID is why Settings pairing works.
//
// Starts a moment after the first frames (bt_tick): panel buffers are in internal RAM by then.
#pragma once

#if FN_BT && FN_WIFI
#error "Bluetooth and Wi-Fi don't fit in internal memory together: turn one of them off"
#endif

// Pending Sync payload (BLE task → frame task). Safe to read from PopkaWatch.ino after weather.h / face.h.
struct BtSyncWx {
  char name[24];
  float lat, lon;
  int16_t now, feels, hi, lo;
  uint8_t kind;   // WX_PARTLY..WX_RAIN
  uint8_t flags;  // bit0 name, bit1 lat/lon, bit2 weather numbers+kind
};

// HID Consumer Control usages (Usage Page 0x0C) — UI + USB commands share these.
enum : uint16_t {
  BT_HID_PLAY_PAUSE = 0x00CD,
  BT_HID_NEXT = 0x00B5,
  BT_HID_PREV = 0x00B6,
  BT_HID_VOL_UP = 0x00E9,
  BT_HID_VOL_DOWN = 0x00EA,
};

#if FN_BT && !defined(__EMSCRIPTEN__)
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLESecurity.h>
#include <BLEHIDDevice.h>
#include <sys/time.h>
#if defined(CONFIG_BLUEDROID_ENABLED)
#include <BLE2902.h>
#endif

// PopkaWatch Sync — same UUID family as docs/ble-sync.md (product base moved here).
static const char *BT_SYNC_SVC = "6b770001-b5a3-f393-e0a9-e50e24dcca9e";
static const char *BT_SYNC_TIME = "6b770002-b5a3-f393-e0a9-e50e24dcca9e";
static const char *BT_SYNC_LOC = "6b770003-b5a3-f393-e0a9-e50e24dcca9e";
static const char *BT_SYNC_WX = "6b770004-b5a3-f393-e0a9-e50e24dcca9e";  // weather blob (was temp-only)
static const char *BT_SYNC_AUTH = "6b770005-b5a3-f393-e0a9-e50e24dcca9e";  // opaque session stub
static const char *BT_SYNC_STATUS = "6b770006-b5a3-f393-e0a9-e50e24dcca9e";

// Report map: one 16-bit array field = consumer usage code (press), then 0 (release).
static const uint8_t BT_HID_MAP[] = {
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x03,  //   Logical Maximum (1023)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x03,  //   Usage Maximum (1023)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection
};

static uint32_t bt_at;       // when to start (ms); 0 — idle / already decided
static bool bt_ready;        // stack inited
static bool bt_want = true;  // shade / commands: radio wanted
static volatile bool bt_conn;
static volatile bool bt_bonded;
static BLEServer *bt_server;
static BLEHIDDevice *bt_hid;
static BLECharacteristic *bt_hid_in;
static BLECharacteristic *bt_status_ch;
static uint32_t bt_hid_release_at;  // ms: send usage 0 after a press
static uint16_t bt_hid_pending;
static portMUX_TYPE bt_mux = portMUX_INITIALIZER_UNLOCKED;

static volatile bool bt_have_time;
static volatile uint64_t bt_pend_time;
static volatile bool bt_have_wx;
static BtSyncWx bt_pend_wx;
static uint8_t bt_auth[128];
static uint8_t bt_auth_n;
static volatile uint8_t bt_status_flags;  // bit0 connected, bit1 bonded, bit2 time once, bit3 wx once

static void bt_status_push() {
  if (!bt_status_ch) return;
  if (bt_conn) bt_status_flags |= 1;
  else bt_status_flags &= (uint8_t)~1;
  if (bt_bonded) bt_status_flags |= 2;
  uint8_t v = bt_status_flags;
  bt_status_ch->setValue(&v, 1);
  if (bt_conn) bt_status_ch->notify();
}

static void bt_queue_time(uint64_t t) {
  if (t < 1735689600ull) return;
  portENTER_CRITICAL(&bt_mux);
  bt_pend_time = t;
  bt_have_time = true;
  portEXIT_CRITICAL(&bt_mux);
  LOG("bt: time queued %llu\n", (unsigned long long)t);
}

static void bt_queue_loc(const uint8_t *data, size_t n) {
  // Binary: float32 lat, float32 lon, then optional UTF-8 name. Or UTF-8 name alone.
  BtSyncWx w{};
  portENTER_CRITICAL(&bt_mux);
  w = bt_pend_wx;
  portEXIT_CRITICAL(&bt_mux);
  if (n >= 8) {
    memcpy(&w.lat, data, 4);
    memcpy(&w.lon, data + 4, 4);
    w.flags |= 2;
    size_t name_n = n - 8;
    if (name_n > 0) {
      if (name_n > sizeof(w.name) - 1) name_n = sizeof(w.name) - 1;
      memcpy(w.name, data + 8, name_n);
      w.name[name_n] = 0;
      w.flags |= 1;
    }
  } else if (n > 0) {
    size_t name_n = n > sizeof(w.name) - 1 ? sizeof(w.name) - 1 : n;
    memcpy(w.name, data, name_n);
    w.name[name_n] = 0;
    w.flags |= 1;
  } else {
    return;
  }
  portENTER_CRITICAL(&bt_mux);
  bt_pend_wx = w;
  bt_have_wx = true;
  portEXIT_CRITICAL(&bt_mux);
  LOG("bt: location queued flags=0x%02x %s\n", w.flags, w.name);
}

static void bt_queue_wx(const uint8_t *data, size_t n) {
  // int16 now, feels, hi, lo (LE); uint8 kind. Optional trailing ignored.
  if (n < 9) return;
  BtSyncWx w{};
  portENTER_CRITICAL(&bt_mux);
  w = bt_pend_wx;
  portEXIT_CRITICAL(&bt_mux);
  int16_t now, feels, hi, lo;
  memcpy(&now, data, 2);
  memcpy(&feels, data + 2, 2);
  memcpy(&hi, data + 4, 2);
  memcpy(&lo, data + 6, 2);
  w.now = now;
  w.feels = feels;
  w.hi = hi;
  w.lo = lo;
  w.kind = data[8] > 3 ? 2 : data[8];
  w.flags |= 4;
  portENTER_CRITICAL(&bt_mux);
  bt_pend_wx = w;
  bt_have_wx = true;
  portEXIT_CRITICAL(&bt_mux);
  LOG("bt: weather queued %d/%d %d..%d kind=%u\n", (int)now, (int)feels, (int)hi, (int)lo, (unsigned)w.kind);
}

class BtServerCbs : public BLEServerCallbacks {
  void onConnect(BLEServer *) override {
    bt_conn = true;
    bt_status_push();
    LOG("bt: connected\n");
  }
  void onDisconnect(BLEServer *) override {
    bt_conn = false;
    bt_status_push();
    LOG("bt: disconnected\n");
    if (bt_want) BLEDevice::startAdvertising();
  }
};

class BtSecurityCbs : public BLESecurityCallbacks {
  bool onSecurityRequest() override { return true; }
#if defined(CONFIG_BLUEDROID_ENABLED)
  void onAuthenticationComplete(esp_ble_auth_cmpl_t cmpl) override {
    bt_bonded = cmpl.success;
    bt_status_push();
    LOG("bt: bond %s\n", cmpl.success ? "ok" : "fail");
  }
#elif defined(CONFIG_NIMBLE_ENABLED)
  void onAuthenticationComplete(ble_gap_conn_desc *desc) override {
    bt_bonded = desc && desc->sec_state.encrypted;
    bt_status_push();
    LOG("bt: bond %s\n", bt_bonded ? "ok" : "fail");
  }
#endif
  uint32_t onPassKeyRequest() override { return 0; }
  void onPassKeyNotify(uint32_t) override {}
  bool onConfirmPIN(uint32_t) override { return true; }
};

class BtTimeCbs : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override {
    uint8_t *d = ch->getData();
    size_t n = ch->getLength();
    uint64_t t = 0;
    if (n >= 8) memcpy(&t, d, 8);
    else if (n >= 4) {
      uint32_t t32 = 0;
      memcpy(&t32, d, 4);
      t = t32;
    }
    bt_queue_time(t);
    bt_status_flags |= 4;
    bt_status_push();
  }
  void onRead(BLECharacteristic *ch) override {
    const uint64_t t = (uint64_t)time(nullptr);
    ch->setValue((uint8_t *)&t, 8);
  }
};

class BtLocCbs : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override {
    bt_queue_loc(ch->getData(), ch->getLength());
    bt_status_flags |= 8;
    bt_status_push();
  }
};

class BtWxCbs : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override {
    bt_queue_wx(ch->getData(), ch->getLength());
    bt_status_flags |= 8;
    bt_status_push();
  }
};

class BtAuthCbs : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override {
    size_t n = ch->getLength();
    if (n > sizeof(bt_auth)) n = sizeof(bt_auth);
    memcpy(bt_auth, ch->getData(), n);
    bt_auth_n = (uint8_t)n;
    LOG("bt: auth %u bytes (session stub; no API keys)\n", (unsigned)n);
  }
  void onRead(BLECharacteristic *ch) override { ch->setValue(bt_auth, bt_auth_n); }
};

static BtServerCbs bt_server_cbs;
static BtSecurityCbs bt_sec_cbs;
static BtTimeCbs bt_time_cbs;
static BtLocCbs bt_loc_cbs;
static BtWxCbs bt_wx_cbs;
static BtAuthCbs bt_auth_cbs;

static void bt_hid_send(uint16_t usage) {
  if (!bt_hid_in || !bt_conn) {
    LOG("bt: media skipped (need paired HID link)\n");
    return;
  }
  uint8_t report[2] = {(uint8_t)(usage & 0xff), (uint8_t)(usage >> 8)};
  bt_hid_in->setValue(report, 2);
  bt_hid_in->notify();
  bt_hid_pending = usage;
  bt_hid_release_at = millis() + 40;
  LOG("bt: media usage 0x%04x\n", (unsigned)usage);
}

static void bt_media(uint16_t usage) { bt_hid_send(usage); }

static void bt_apply_adv() {
  if (!bt_ready) return;
  if (bt_want) BLEDevice::startAdvertising();
  else BLEDevice::stopAdvertising();
  LOG("bt: %s\n", bt_want ? (bt_conn ? "on (connected)" : "on (discoverable)") : "off");
}

static void bt_stack_init() {
  const unsigned before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  if (!BLEDevice::init("PopkaWatch")) {
    LOG("bt: init failed\n");
    return;
  }

  BLESecurity *sec = new BLESecurity();
  sec->setCapability(ESP_IO_CAP_NONE);
  sec->setAuthenticationMode(true, false, true);  // bond, no MITM, secure conn — Just Works
  BLEDevice::setSecurityCallbacks(&bt_sec_cbs);

  bt_server = BLEDevice::createServer();
  bt_server->setCallbacks(&bt_server_cbs);
  bt_server->advertiseOnDisconnect(true);

  // --- HID Consumer Control (iOS Settings pairing path + phone media keys) ---
  bt_hid = new BLEHIDDevice(bt_server);
  bt_hid->manufacturer()->setValue("PopkaStudio");
  bt_hid->pnp(0x02, 0x50CA, 0x0001, 0x0110);
  bt_hid->hidInfo(0x00, 0x01);
  bt_hid->reportMap((uint8_t *)BT_HID_MAP, sizeof(BT_HID_MAP));
  bt_hid_in = bt_hid->inputReport(1);
  bt_hid->setBatteryLevel(100);
  bt_hid->startServices();

  // --- PopkaWatch Sync GATT (companion pushes time / loc / weather) ---
  BLEService *sync = bt_server->createService(BT_SYNC_SVC);
  BLECharacteristic *time_ch =
      sync->createCharacteristic(BT_SYNC_TIME, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
                                                   BLECharacteristic::PROPERTY_WRITE_NR);
  time_ch->setCallbacks(&bt_time_cbs);
  uint64_t t0 = 0;
  time_ch->setValue((uint8_t *)&t0, 8);

  BLECharacteristic *loc_ch =
      sync->createCharacteristic(BT_SYNC_LOC, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
                                                  BLECharacteristic::PROPERTY_WRITE_NR);
  loc_ch->setCallbacks(&bt_loc_cbs);

  BLECharacteristic *wx_ch =
      sync->createCharacteristic(BT_SYNC_WX, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
                                                 BLECharacteristic::PROPERTY_WRITE_NR);
  wx_ch->setCallbacks(&bt_wx_cbs);

  BLECharacteristic *auth_ch =
      sync->createCharacteristic(BT_SYNC_AUTH, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  auth_ch->setCallbacks(&bt_auth_cbs);

  bt_status_ch = sync->createCharacteristic(
      BT_SYNC_STATUS, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
#if defined(CONFIG_BLUEDROID_ENABLED)
  bt_status_ch->addDescriptor(new BLE2902());
#endif
  uint8_t st = 0;
  bt_status_ch->setValue(&st, 1);
  sync->start();

  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->setAppearance(0x00C0);  // generic watch
  adv->addServiceUUID(bt_hid->hidService()->getUUID());
  adv->addServiceUUID(BT_SYNC_SVC);
  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);
  adv->setMaxPreferred(0x12);

  bt_ready = true;
  if (bt_want) BLEDevice::startAdvertising();
  LOG("bt: on, PopkaWatch HID+Sync, free internal %u -> %u KB (largest %u KB)\n", before,
      (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
      (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024));
}

static void bt_begin() {
  bt_want = true;
  bt_at = millis() + 1500;
  halo_command("bt", [](const char *a) {
    while (*a == ' ') a++;
    if (!*a || !strncmp(a, "status", 6)) {
      LOG("bt: want=%d ready=%d conn=%d bond=%d auth=%u\n", (int)bt_want, (int)bt_ready, (int)bt_conn, (int)bt_bonded,
          (unsigned)bt_auth_n);
      return;
    }
    if (!strncmp(a, "on", 2)) {
      bt_want = true;
      if (bt_ready) bt_apply_adv();
      else if (!bt_at) bt_at = millis() + 200;
      return;
    }
    if (!strncmp(a, "off", 3)) {
      bt_want = false;
      bt_at = 0;
      bt_apply_adv();
      return;
    }
    if (!strncmp(a, "media", 5)) {
      a += 5;
      while (*a == ' ') a++;
      if (!strncmp(a, "play", 4) || !strncmp(a, "pause", 5) || !strncmp(a, "playpause", 9)) bt_media(BT_HID_PLAY_PAUSE);
      else if (!strncmp(a, "next", 4)) bt_media(BT_HID_NEXT);
      else if (!strncmp(a, "prev", 4)) bt_media(BT_HID_PREV);
      else if (!strncmp(a, "vol+", 4) || !strncmp(a, "up", 2)) bt_media(BT_HID_VOL_UP);
      else if (!strncmp(a, "vol-", 4) || !strncmp(a, "down", 4)) bt_media(BT_HID_VOL_DOWN);
      else LOG("bt: media play|next|prev|vol+|vol-\n");
      return;
    }
    LOG("bt: status|on|off|media …\n");
  });
}

static bool bt_is_on() { return bt_want; }
static bool bt_is_connected() { return bt_conn; }
static bool bt_is_bonded() { return bt_bonded; }
static bool bt_hid_ready() { return bt_ready && bt_hid; }  // HID stack present (media keys usable after pair)

static void bt_set(bool on) {
  bt_want = on;
  if (!on) {
    bt_at = 0;
    bt_apply_adv();
    return;
  }
  if (bt_ready) bt_apply_adv();
  else if (!bt_at) bt_at = millis() + 200;
}

static void bt_toggle() { bt_set(!bt_want); }

static const char *bt_shade_sub() {
  if (!bt_want) return "Off";
  if (bt_conn) return "Connected";
  return "Discoverable";
}

// Radio housekeeping from loop(): HID key release + battery level from the real fuel gauge when present.
static void bt_tick() {
  if (bt_at && (int32_t)(millis() - bt_at) >= 0) {
    bt_at = 0;
    if (bt_want) bt_stack_init();
  }
  if (bt_hid_release_at && (int32_t)(millis() - bt_hid_release_at) >= 0) {
    bt_hid_release_at = 0;
    if (bt_hid_in && bt_conn) {
      uint8_t z[2] = {0, 0};
      bt_hid_in->setValue(z, 2);
      bt_hid_in->notify();
    }
    bt_hid_pending = 0;
  }
  static uint32_t bat_at;
  if (bt_hid && bt_ready && millis() - bat_at > 15000) {
    bat_at = millis();
    HaloBattery b = halo_battery();
    uint8_t pct = 100;
    if (b.ok && b.present && b.percent >= 0) pct = (uint8_t)constrain(b.percent, 0, 100);
    bt_hid->setBatteryLevel(pct);
  }
}

// Consume pending Sync into the watch clock / weather. Call from update() after weather.h + face.h.
static bool bt_consume_time(uint64_t *out) {
  if (!bt_have_time) return false;
  portENTER_CRITICAL(&bt_mux);
  *out = bt_pend_time;
  bt_have_time = false;
  portEXIT_CRITICAL(&bt_mux);
  return true;
}

static bool bt_consume_wx(BtSyncWx *out) {
  if (!bt_have_wx) return false;
  portENTER_CRITICAL(&bt_mux);
  *out = bt_pend_wx;
  bt_pend_wx.flags = 0;
  bt_have_wx = false;
  portEXIT_CRITICAL(&bt_mux);
  return true;
}

#else
// Editor page (or FN_BT off): shade mirrors Functions → Bluetooth via `shade bt on|off`
#ifdef __EMSCRIPTEN__
static bool bt_want;
static void bt_begin() { bt_want = false; }
static void bt_tick() {}
static bool bt_is_on() { return bt_want; }
static bool bt_is_connected() { return false; }
static bool bt_is_bonded() { return false; }
static bool bt_hid_ready() { return false; }
static void bt_set(bool on) { bt_want = on; }
static void bt_toggle() { bt_want = !bt_want; }
static const char *bt_shade_sub() { return bt_want ? "Discoverable" : "Off"; }
static bool bt_consume_time(uint64_t *) { return false; }
static bool bt_consume_wx(BtSyncWx *) { return false; }
static void bt_media(uint16_t) {}
#else
static inline void bt_begin() {}
static inline void bt_tick() {}
static inline bool bt_is_on() { return false; }
static inline bool bt_is_connected() { return false; }
static inline bool bt_is_bonded() { return false; }
static inline bool bt_hid_ready() { return false; }
static inline void bt_set(bool) {}
static inline void bt_toggle() {}
static inline const char *bt_shade_sub() { return "Off"; }
static inline bool bt_consume_time(uint64_t *) { return false; }
static inline bool bt_consume_wx(BtSyncWx *) { return false; }
static inline void bt_media(uint16_t) {}
#endif
#endif
