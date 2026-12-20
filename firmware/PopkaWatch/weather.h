// weather.h — the weather the watch shows. The cities are picked in the editor (the Weather screen's pages, one each;
// the first — the watch face's pill too); wxdata.h, written by studio.py, has them with the weather the editor had at
// Flash. Then, with Wi-Fi on, the board asks Open-Meteo itself every 15 minutes (wxfetch.h) — the same numbers the
// editor shows. HaloWatch's four fictional days stay for the commands demo and wx N (everything rolls on cue).

#define WX_MAX 6     // cities at most (the editor: state.js WX_MAX)
#define WX_HOURS 3   // the hourly pill: this hour and the next two
#define WX_AHEAD 24  // hours of forecast kept: the pill picks the ones from this hour on
#define WX_NONE INT16_MIN  // no number yet: "--"
#define WX_DAYS 7    // days of forecast kept, today first (the weather widgets' Week ahead: wxwidgets.h; 5 on the watch)
// The weather widgets' numbers (wxwidgets.h): only in a firmware with one of them (FN_WXW, config.h), always in the
// page's engines (both boards: the 7-inch one has them since 15 Nov 2026) — another firmware's weather stays as it was
// The weather station (station.h — the C6 with System → Weather on): it keeps a watch's weather, the widgets' numbers too
#if defined(FN_STATION) && FN_STATION && !defined(__EMSCRIPTEN__)
#define HAS_STATION 1
#else
#define HAS_STATION 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_WXW) && FN_WXW) || HAS_STATION
#define WX_MORE 1
#else
#define WX_MORE 0
#endif

enum : uint8_t { WX_PARTLY, WX_SUN, WX_CLOUD, WX_RAIN };
// What the screens show of a city now
struct WxDay {
  int16_t now, hi, lo;
  uint8_t kind;
  uint8_t hour_kind[WX_HOURS];  // this hour and the next two
  int16_t feels;                // what it feels like
};
// A city and its weather as Open-Meteo gave it: now, feels like, today's high and low (in the city's own day), the sky,
// and the sky of the next WX_AHEAD hours from t0
struct WxCity {
  char name[24];
  float lat, lon;
  int16_t now, feels, hi, lo;
  uint8_t kind;
  uint32_t t0;  // the first forecast hour (unix time; 0 — no forecast)
  uint8_t hk[WX_AHEAD];
  int16_t ht[WX_AHEAD];  // the temperature of each of those hours (WX_NONE — not known; the face's Forecast widget)
#if WX_MORE
  // For the weather widgets (wxwidgets.h, 14 Nov 2026): the pressure now (hPa) and of each hour (hPa − 900; 0 — not
  // known), snow (the sky's kind says cloud: the other screens have four icons) now and in each hour (bit j), and the
  // next WX_DAYS days from today: the sky, the high and the low, snow (bit j)
  int16_t pres;
  uint8_t hp[WX_AHEAD];
  uint8_t snow;
  uint32_t hsnow;
  uint8_t dk[WX_DAYS];
  int16_t dhi[WX_DAYS], dlo[WX_DAYS];
  uint8_t dsnow;
#endif
};

// HaloWatch's fictional days (demo, wx N)
static const WxDay WX_DEMO[] = {
    {19, 21, 12, WX_PARTLY, {WX_PARTLY, WX_SUN, WX_PARTLY}, 18},
    {23, 25, 14, WX_SUN, {WX_SUN, WX_SUN, WX_PARTLY}, 25},
    {16, 17, 11, WX_CLOUD, {WX_CLOUD, WX_PARTLY, WX_CLOUD}, 14},
    {12, 13, 9, WX_RAIN, {WX_RAIN, WX_CLOUD, WX_RAIN}, 9},
};
#define WX_DEMO_N (int)(sizeof(WX_DEMO) / sizeof(WX_DEMO[0]))

// Open-Meteo's sky (WMO code) as one of the four icons
static inline uint8_t wx_kind_of(int wmo) {
  if (wmo <= 1) return WX_SUN;
  if (wmo == 2) return WX_PARTLY;
  if (wmo == 3 || wmo == 45 || wmo == 48 || (wmo >= 71 && wmo <= 77) || wmo == 85 || wmo == 86) return WX_CLOUD;  // (snow too)
  return WX_RAIN;  // drizzle, rain, showers, thunder
}
static inline bool wx_snow_of(int wmo) {  // snow (its kind is WX_CLOUD)
  return (wmo >= 71 && wmo <= 77) || wmo == 85 || wmo == 86;
}

// The sky in a word (WX_PARTLY … WX_RAIN; 4 — snow, the weather widgets' WX_SNOW) in the language of the kind of layer
// that shows it (lang.h): "Partly cloudy" (WXW_TITLE), "partly cloudy" (WXW_LOWER), "PARTLY CLOUDY" (WXW_UPPER). The
// Russian is as short as the English or shorter: «Малооблачно», «Ясно», «Облачно», «Дождь», «Снег»
enum : uint8_t { WXW_TITLE, WXW_LOWER, WXW_UPPER };
static const char *wx_word(int kind, int sky, uint8_t cs = WXW_TITLE) {
  static const char *const EN[3][5] = {{"Partly cloudy", "Sunny", "Cloudy", "Rain", "Snow"},
                                       {"partly cloudy", "sunny", "cloudy", "rain", "snow"},
                                       {"PARTLY CLOUDY", "SUNNY", "CLOUDY", "RAIN", "SNOW"}};
  if (sky < 0 || sky > 4) sky = WX_CLOUD;
  if (cs > WXW_UPPER) cs = WXW_TITLE;
#if HAS_LANG
  static const char *const RU[3][5] = {{"Малооблачно", "Ясно", "Облачно", "Дождь", "Снег"},
                                       {"малооблачно", "ясно", "облачно", "дождь", "снег"},
                                       {"МАЛООБЛАЧНО", "ЯСНО", "ОБЛАЧНО", "ДОЖДЬ", "СНЕГ"}};
  if (lang_ru(kind)) return RU[cs][sky];
#else
  (void)kind;
#endif
  return EN[cs][sky];
}

#include "wxdata.h"  // WXD_N, WXD_F and wx_city[] — the editor's cities and their weather at Flash
#if HAS_STATION
// The station fetches its watch's cities in its watch's units (station.h: they come with the watch's request); when
// fresh weather reached the cities (wx_poll — UTC s; 0 — never)
static bool wx_units_f = WXD_F;
#define WX_FAHR wx_units_f
static uint32_t st_wx_at;
#else
#define WX_FAHR WXD_F
#endif

static int wx_pages = WXD_N;  // cities = pages
static int wx_demo = -1;      // a fictional day on show (demo, wx N); -1 — the real weather

// What page p shows now (a demo: page 0 the demo day, the others the next ones)
static WxDay wx_day(int page) {
  page = page < 0 ? 0 : page >= wx_pages ? wx_pages - 1 : page;
  if (wx_demo >= 0) return WX_DEMO[(wx_demo + page) % WX_DEMO_N];
  const WxCity &c = wx_city[page];
  WxDay d = {c.now, c.hi, c.lo, c.kind, {c.kind, c.kind, c.kind}, c.feels};
  if (!c.t0) return d;
  int k = 0;
  if (time(nullptr) > (time_t)c.t0) k = (int)((time(nullptr) - (time_t)c.t0) / 3600);
  for (int j = 0; j < WX_HOURS; j++) d.hour_kind[j] = c.hk[k + j < WX_AHEAD ? k + j : WX_AHEAD - 1];
  // "Now" from an hour on: the forecast's own hour, not the hour the weather came in (10 Dec 2026: the phone away for
  // hours — the face showed the morning's degrees in the evening); past the forecast — nothing known: "--"
  if (k >= WX_AHEAD) d.now = WX_NONE;
  else if (k >= 1 && c.ht[k] != WX_NONE) d.now = c.ht[k], d.kind = c.hk[k];
#if WX_MORE
  // After midnight: today's high and low, not those of the day the weather came in (dhi[0] — that day: the same as hi)
  if (k >= 1 && c.dhi[0] == c.hi) {
    const time_t now = time(nullptr), was = (time_t)c.t0;
    struct tm a, b;
    localtime_r(&was, &a), localtime_r(&now, &b);
    int days = b.tm_yday - a.tm_yday;
    if (days < 0) days += 365 + ((a.tm_year % 4) == 0);  // (over the New Year)
    if (days > 0 && days < WX_DAYS && c.dhi[days] != WX_NONE && c.dlo[days] != WX_NONE) d.hi = c.dhi[days], d.lo = c.dlo[days];
  }
#endif
  return d;
}

// "21°", "--°" (nothing yet); a number alone: "21", "--"
static inline void wx_deg(char *s, size_t n, int16_t v) {
  if (v == WX_NONE) snprintf(s, n, "--°");
  else snprintf(s, n, "%d°", v);
}
static inline void wx_num(char *s, size_t n, int16_t v) {
  if (v == WX_NONE) snprintf(s, n, "--");
  else snprintf(s, n, "%d", v);
}
