// Preferences.h — the settings in flash: the same calls and keys as the ESP32's (its NVS), kept here as small files of
// LittleFS in the flash's last 2 MB (halo_rp_prefs.cpp). A value that is there already is not written again.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

class Preferences {
 public:
  bool begin(const char *name, bool read_only = false, const char * = nullptr);
  void end() { open_ = false; }
  bool clear();
  bool remove(const char *key);
  bool isKey(const char *key) { return getBytesLength(key) > 0; }

  size_t putBytes(const char *key, const void *v, size_t n);
  size_t getBytesLength(const char *key);
  size_t getBytes(const char *key, void *buf, size_t max);

  size_t putString(const char *key, const char *s) { return putBytes(key, s, strlen(s) + 1); }
  size_t getString(const char *key, char *buf, size_t max) {
    const size_t n = getBytes(key, buf, max);
    if (max) buf[n < max ? n : max - 1] = 0;
    return n;
  }
  size_t putUChar(const char *key, uint8_t v) { return put(key, v); }
  uint8_t getUChar(const char *key, uint8_t d = 0) { return get(key, d); }
  size_t putChar(const char *key, int8_t v) { return put(key, v); }
  int8_t getChar(const char *key, int8_t d = 0) { return get(key, d); }
  size_t putBool(const char *key, bool v) { return put<uint8_t>(key, v); }
  bool getBool(const char *key, bool d = false) { return get<uint8_t>(key, d) != 0; }
  size_t putShort(const char *key, int16_t v) { return put(key, v); }
  int16_t getShort(const char *key, int16_t d = 0) { return get(key, d); }
  size_t putUShort(const char *key, uint16_t v) { return put(key, v); }
  uint16_t getUShort(const char *key, uint16_t d = 0) { return get(key, d); }
  size_t putInt(const char *key, int32_t v) { return put(key, v); }
  int32_t getInt(const char *key, int32_t d = 0) { return get(key, d); }
  size_t putUInt(const char *key, uint32_t v) { return put(key, v); }
  uint32_t getUInt(const char *key, uint32_t d = 0) { return get(key, d); }
  size_t putLong64(const char *key, int64_t v) { return put(key, v); }
  int64_t getLong64(const char *key, int64_t d = 0) { return get(key, d); }
  size_t putULong64(const char *key, uint64_t v) { return put(key, v); }
  uint64_t getULong64(const char *key, uint64_t d = 0) { return get(key, d); }
  size_t putFloat(const char *key, float v) { return put(key, v); }
  float getFloat(const char *key, float d = 0) { return get(key, d); }

 private:
  char ns_[16] = "";
  bool open_ = false, ro_ = false;
  bool path(char *out, size_t n, const char *key) const;
  template <class T> size_t put(const char *key, T v) { return putBytes(key, &v, sizeof(v)); }
  template <class T> T get(const char *key, T d) {
    T v;
    return getBytesLength(key) == sizeof(v) && getBytes(key, &v, sizeof(v)) == sizeof(v) ? v : d;
  }
};
