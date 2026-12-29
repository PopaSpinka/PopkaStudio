// The firmware's settings on the RP2350 board (esp/Preferences.h): each key is a small file, /p/<name>/<key>, of a
// LittleFS in the flash's last 2 MB — it survives a power cut in the middle of a write and spreads the wear. A write
// stops both cores while the flash is busy (well under a millisecond a page; now and then a sector's erase, tens of
// ms): the firmware writes from loop(), as on the ESP32, where a write stops the flash too.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <LittleFS.h>
#include <Preferences.h>

static SemaphoreHandle_t mx;
static int8_t ready;  // 0 — not tried, 1 — the files are there, -1 — no file system

static bool files() {
  if (!mx) {  // (the first call is the sketch's setup: one task)
    mx = xSemaphoreCreateMutex();
    LittleFS.setConfig(LittleFSConfig(true));  // (formatted by itself the first time)
    ready = LittleFS.begin() ? 1 : -1;
    if (ready > 0) LittleFS.mkdir("/p");
    else LOG("settings: no file system in the flash — nothing will be kept\n");
    hc_flash_clock();
  }
  return ready > 0;
}

struct Lock {
  Lock() { xSemaphoreTake(mx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mx); }
};

bool Preferences::path(char *out, size_t n, const char *key) const {
  return open_ && key && *key && snprintf(out, n, "/p/%s/%s", ns_, key) < (int)n;
}

bool Preferences::begin(const char *name, bool read_only, const char *) {
  if (!name || !files()) return false;
  snprintf(ns_, sizeof(ns_), "%s", name);
  return ro_ = read_only, open_ = true;
}

size_t Preferences::getBytesLength(const char *key) {
  char p[48];
  if (!path(p, sizeof(p), key)) return 0;
  Lock l;
  File f = LittleFS.open(p, "r");
  return f ? f.size() : 0;
}

size_t Preferences::getBytes(const char *key, void *buf, size_t max) {
  char p[48];
  if (!path(p, sizeof(p), key)) return 0;
  Lock l;
  File f = LittleFS.open(p, "r");
  if (!f || f.size() > max) return 0;  // (as NVS: a value that does not fit is not given in part)
  const int n = f.read((uint8_t *)buf, max);
  return n > 0 ? n : 0;
}

static bool same(const char *p, const uint8_t *v, size_t n) {
  File f = LittleFS.open(p, "r");
  if (!f || f.size() != n) return false;
  uint8_t b[64];
  for (size_t at = 0; at < n;) {
    const int k = f.read(b, min(sizeof(b), n - at));
    if (k <= 0 || memcmp(b, v + at, k)) return false;
    at += k;
  }
  return true;
}

size_t Preferences::putBytes(const char *key, const void *v, size_t n) {
  char p[48];
  if (ro_ || !path(p, sizeof(p), key)) return 0;
  Lock l;
  if (same(p, (const uint8_t *)v, n)) return n;
  File f = LittleFS.open(p, "w");  // (its folder is made with it)
  if (!f) return 0;
  const size_t k = f.write((const uint8_t *)v, n);
  f.close();
  hc_flash_clock();
  return k;
}

bool Preferences::remove(const char *key) {
  char p[48];
  if (ro_ || !path(p, sizeof(p), key)) return false;
  Lock l;
  const bool ok = LittleFS.remove(p);
  hc_flash_clock();
  return ok;
}

bool Preferences::clear() {
  if (ro_ || !open_) return false;
  char dir[24], p[48];
  snprintf(dir, sizeof(dir), "/p/%s", ns_);
  Lock l;
  for (int guard = 0; guard < 256; guard++) {  // (one at a time: a folder is not walked while it changes)
    Dir d = LittleFS.openDir(dir);
    if (!d.next()) break;
    snprintf(p, sizeof(p), "%s/%s", dir, d.fileName().c_str());
    if (!LittleFS.remove(p)) break;
  }
  hc_flash_clock();
  return true;
}

#endif  // HALO_BOARD_RP2350_AMOLED18
