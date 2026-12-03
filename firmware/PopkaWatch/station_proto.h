// station_proto.h — the watch and its weather station over Bluetooth LE (30 Nov 2026, the user: "the weather not over
// Wi-Fi — over Bluetooth from the C6; the watch's Wi-Fi never on"). One header for both sides: station.h (the
// ESP32-C6-LCD-1.47 — the station, on USB power) and wxble.h (the 2.06 — the watch, on its battery).
//
// The station keeps the weather of the watch's cities fresh over Wi-Fi (Open-Meteo, wxfetch.h) and advertises itself
// all the time (its service below, every 100 ms: the watch finds it at once). The watch turns Bluetooth on only for an
// exchange — connects (to the address it remembers; the first time it looks for the service), writes its request (its
// battery and its cities) and takes the answer (the weather and the time) in a few notifications; then Bluetooth off.
// Either board may be switched off and on: the watch keeps the station's address, the station the watch's cities.
//
// Request (the watch writes ST_REQ, one write: 8 + 32 · cities ≤ 200 bytes): 'P' 'W', ST_VER, battery % (int8, −1 —
// not known), mV (u16), flags (bit 0 — charging, bit 1 — on USB, bit 2 — Fahrenheit), cities; then each city: lat,
// lon (float), name (24 bytes, ends with 0); then (1 Dec 2026) 'U', its battery run (energy.h, the wall clock — UTC s):
// unplugged at (u32; 0 — none), plugged in again at (u32; 0 — still on battery), the percent when unplugged (int8; −1 —
// not known): the station's timer counts from the unplugging itself, not from the exchange that told it.
// Answer (the station notifies ST_DATA, in pieces of [index, count] + up to ST_PIECE bytes; the pieces of one answer
// come in order): 'P' 'S', ST_VER, status (ST_*), the station's time now (UTC s; 0 — not set yet), when the weather
// came (UTC s; 0 — never), cities, hours and days a city, flags (bit 0 — Fahrenheit); then with ST_OK each city
// (st_put_city: its WxCity numbers, the station's firmware has all of them — WX_MORE). ST_FETCHING — no weather in it:
// the station is fetching the watch's cities now (they changed, or it has just started) — the next answer brings it.
// Numbers little-endian, byte by byte (the two chips need not lay structs out alike).
#pragma once

#define ST_NAME "PopkaStation"
#define ST_SERVICE "8b3c0001-7a1e-4b5d-9c2f-504f504b5354"
#define ST_REQ "8b3c0002-7a1e-4b5d-9c2f-504f504b5354"   // the watch writes
#define ST_DATA "8b3c0003-7a1e-4b5d-9c2f-504f504b5354"  // the station notifies
#define ST_VER 1
#define ST_PIECE 236  // a notification: 2 bytes (index, count) + up to this many (the watch asks for MTU 247)
#define ST_HEAD 16
#define ST_CITY_BYTES (5 * 2 + 3 + 2 * 4 + WX_AHEAD * 4 + WX_DAYS * 5)
#define ST_ANS_MAX (ST_HEAD + WX_MAX * ST_CITY_BYTES)
#define ST_REQ_MAX (8 + WX_MAX * 32 + 10)
enum : uint8_t { ST_OK, ST_FETCHING, ST_NOWX };
enum : uint8_t { STF_CHARGING = 1, STF_USB = 2, STF_FAHRENHEIT = 4 };

static inline void st_put8(uint8_t *&p, int v) {
  *p++ = (uint8_t)v;
}
static inline void st_put16(uint8_t *&p, int v) {
  *p++ = (uint8_t)(v & 0xFF), *p++ = (uint8_t)((v >> 8) & 0xFF);
}
static inline void st_put32(uint8_t *&p, uint32_t v) {
  for (int i = 0; i < 4; i++) *p++ = (uint8_t)(v >> (8 * i));
}
static inline void st_putf(uint8_t *&p, float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  st_put32(p, u);
}
static inline uint8_t st_get8(const uint8_t *&p) {
  return *p++;
}
static inline int16_t st_get16(const uint8_t *&p) {
  const int16_t v = (int16_t)(p[0] | p[1] << 8);
  p += 2;
  return v;
}
static inline uint32_t st_get32(const uint8_t *&p) {
  const uint32_t v = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
  p += 4;
  return v;
}
static inline float st_getf(const uint8_t *&p) {
  const uint32_t u = st_get32(p);
  float f;
  memcpy(&f, &u, 4);
  return f;
}

// A city's weather into an answer (the station: its WxCity has the weather widgets' numbers too — WX_MORE)
#if WX_MORE
static void st_put_city(uint8_t *&p, const WxCity &c) {
  st_put16(p, c.now), st_put16(p, c.feels), st_put16(p, c.hi), st_put16(p, c.lo), st_put16(p, c.pres);
  st_put8(p, c.kind), st_put8(p, c.snow), st_put8(p, c.dsnow);
  st_put32(p, c.t0), st_put32(p, c.hsnow);
  for (int j = 0; j < WX_AHEAD; j++) st_put8(p, c.hk[j]), st_put16(p, c.ht[j]), st_put8(p, c.hp[j]);
  for (int j = 0; j < WX_DAYS; j++) st_put8(p, c.dk[j]), st_put16(p, c.dhi[j]), st_put16(p, c.dlo[j]);
}
#endif
// … and out of one (the watch: what its firmware keeps — without the weather widgets, only the screens' numbers)
static void st_get_city(const uint8_t *&p, WxCity &c) {
  c.now = st_get16(p), c.feels = st_get16(p), c.hi = st_get16(p), c.lo = st_get16(p);
  const int16_t pres = st_get16(p);
  c.kind = st_get8(p);
  const uint8_t snow = st_get8(p), dsnow = st_get8(p);
  c.t0 = st_get32(p);
  const uint32_t hsnow = st_get32(p);
#if WX_MORE
  c.pres = pres, c.snow = snow, c.dsnow = dsnow, c.hsnow = hsnow;
#else
  (void)pres, (void)snow, (void)dsnow, (void)hsnow;
#endif
  for (int j = 0; j < WX_AHEAD; j++) {
    c.hk[j] = st_get8(p), c.ht[j] = st_get16(p);
    const uint8_t hp = st_get8(p);
#if WX_MORE
    c.hp[j] = hp;
#else
    (void)hp;
#endif
  }
  for (int j = 0; j < WX_DAYS; j++) {
    const uint8_t dk = st_get8(p);
    const int16_t dhi = st_get16(p), dlo = st_get16(p);
#if WX_MORE
    c.dk[j] = dk, c.dhi[j] = dhi, c.dlo[j] = dlo;
#else
    (void)dk, (void)dhi, (void)dlo;
#endif
  }
}
