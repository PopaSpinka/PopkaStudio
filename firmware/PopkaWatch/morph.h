// morph.h — Dot morph (Layers → Agent → Dot morph): one pool of dots that flows from one picture into another — the
// Agent orb, a clock with seconds, the date, the weather ("22°" over a cloud with rain), a text sent from the editor —
// and stays alive when it lands (it shivers, twinkles, a glint runs over it). The page "Живые точки 2.06"
// (studio/web/mockups/watch206-morph.html, 27 Nov 2026): the user liked it and asked for it on the watch, driven from
// the editor's panel over Live. It is the orb's check mark made general: every dot has a place in the old picture and
// one in the new, and flies between them (eased; not all at once — a stream). A picture is a list of places sampled on
// one hex grid of the screen from a mask: a glyph of the layer's fonts (font — the letters, Cyrillic from Nunito;
// font2 — the digits), or a shape (the cloud, the sun). Places come in groups (a glyph, the cloud): a group the next
// picture has too (the same thing at the same place) keeps its dots; groups at the same slot of the layout (a digit of
// the clock) are matched between themselves — only the digit that changed flies. Extra dots come out of their
// neighbours in the old picture; dots left over fly into the new one and fade (hidden ones ride inside the picture).
// The layer (FaceLayer): dx, dy — its middle; k — its size (the page's 502 × 410 frame: the 2.06 held wide, 1); color,
// color2 — the dots (Solid; Gradient: color → color2); p — the palette (MO_PALS); p2 — the picture (MO_ORB …, MO_TOUR —
// all in turn); p3 — the weather (0..3) + 8 × the flight (MO_WAVE …) + 32 × the density (0..2) + 128 × a replay count
// (a change — the same picture flows again); spacing — life 0..100; color3 — the speed, % (50..200); text — the text.
// Live changes all of it without a Load (the text: live.h "live T …"). On the board a tap shows the next picture; the
// command "morph" drives every Dot morph: morph orb|clock|date|weather|rain|sun|snow|storm|text|tour|next,
// morph say <text>, morph wave|swarm|burst, morph stat.
// Only what changed is redrawn: each dot as drawn (its place to half a pixel, mask, brightness, color) is kept and
// compared, as the orb's; a dot is drawn in the bands it touches only (sorted into bands: rows — or columns, the 2.06
// held wide). What it keeps lives in PSRAM. In Always On it stands still (fc_calm). Only in a firmware whose project
// has it (FN_MORPH); the editor's page always. Included from face.h after agent.h.

#define MO_MAX 1100    // the pool of dots
#define MO_CAP 600     // the most a picture uses (more — its grid sparser): ~700 dots flying cost 17–18 ms a frame on the 2.06
#define MO_TG 900      // places a picture (the cap and the icon's moving parts)
#define MO_GR 112      // groups a picture (a glyph each, the icon's parts)
#define MO_TXT 192     // the text's bytes
#define MO_DISC0 3     // the dots' masks: MO_DISC0 .. MO_DISC0 + MO_DISCS - 1 px across
#define MO_DISCS 22
#ifdef HALO_TALL_BANDS  // (the 2.06 held wide: a band is a column of the screen — the dots by columns)
#define MO_BW HALO_BAND_COLS
#define MO_BK ((HALO_W + MO_BW - 1) / MO_BW)
#else
#define MO_BW HALO_ROWS
#define MO_BK ((HALO_H + MO_BW - 1) / MO_BW)
#endif
#define MO_W 502.0f  // the design frame (the page's): the 2.06 held wide
#define MO_CX 251.0f
#define MO_CY 205.0f
#define MO_LUT 1024

enum : uint8_t { MO_ORB, MO_CLOCK, MO_DATE, MO_WX, MO_TEXT, MO_TOUR, MO_FACE, MO_HOME };  // (MO_HOME — the face's lines)
enum : uint8_t { MO_WAVE, MO_SWARM, MO_BURST };  // (the swirl went, 27 Nov 2026: the user kept the wave)
enum : uint8_t { MK_TXT, MK_SPH, MK_RAIN, MK_RAY, MK_SNOW, MK_BOLT, MK_CLOUD, MK_SUN };
enum : uint8_t { MS_NONE, MS_SEC, MS_DROP, MS_SUN, MS_RAY, MS_FLAKE, MS_BOLT, MS_SPHERE, MS_DIM, MS_CLOUD, MS_HOME };
static const char *const MO_PIC_NAMES[] = {"orb", "clock", "date", "weather", "text", "tour", "face", "home"};
static const char *const MO_FLY_NAMES[] = {"wave", "swarm", "burst"};
static const char *const MO_WX_NAMES[] = {"rain", "sun", "snow", "storm"};
static const char *const MO_WX_TEMP[] = {"22°", "28°", "−3°", "27°"};
static const char *const MO_MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August",
                                        "September", "October", "November", "December"};
static const char *const MO_DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
// the same in Russian (lang.h: TR — the layer's Language; the messages keep their own ru/en line, M.lang): the month as
// a date has it («28 Августа»), the day
static const char *const MO_MONTHS_RU[] = {"Января", "Февраля", "Марта", "Апреля", "Мая", "Июня", "Июля", "Августа",
                                           "Сентября", "Октября", "Ноября", "Декабря"};
static const char *const MO_DAYS_RU[] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
static const uint16_t MO_SPH_N[3] = {250, 340, 450};
static const float MO_DENS[3] = {0.8f, 1, 1.25f};
// The palettes (the page's): 0 Solid (color), 1 Mint, 2 Lavender, 3 Sunset, 4 Ocean, 5 Rainbow, 6 Meaning (each thing
// its own color, the rest — color), 7 Gradient (color → color2)
static const uint32_t MO_STOPS[5][3] = {{0, 0, 0}, {0x60E8BE, 0xAAFFE2, 0}, {0xCEBAFF, 0x8CB6FF, 0},
                                        {0xFFBA4A, 0xFF6E8C, 0xC47CFF}, {0x4CA0FF, 0x56ECCE, 0}};
static const uint32_t MO_SEM[20] = {0, 0xFFC979, 0x7CC4FF, 0xFFD36B, 0xFFB042, 0xE4F2FF, 0xFFE478, 0xB0BCFF, 0xC8CCD6, 0xE8EEF8,
                                    // the smart home's icons (MS_HOME + their number)
                                    0xFFC45C, 0x6EE2B4, 0x96D6FF, 0xFFBA5A, 0xFFE26E, 0x78DE96, 0x82BAFF, 0xFF9660, 0xCCB0FF, 0xFF8478};
// Dot watch face (MO_FACE; the page watch206-face.html, 27 Nov 2026): the clock, the date, the weather, the orb by
// swipes; a tap on the orb — one of these lines with its icon (Material Symbols — the layer's font3), then the orb again
struct MoHomeLine {
  uint16_t code;
  const char *ru, *en;
};
static const MoHomeLine MO_HOME_LINES[10] = {
    {0xe855, "Будильник на\u00a06:00", "Alarm set for\u00a06:00"},  // alarm
    {0xefc5, "Пылесос начал уборку", "The vacuum is cleaning"},       // vacuum
    {0xeb3b, "Кондиционер охлаждает", "The AC is cooling"},           // ac_unit
    {0xefff, "Звонят в дверь", "Someone is at the door"},             // doorbell
    {0xe90f, "Свет в гостиной включён", "Living room lights on"},     // lightbulb
    {0xe899, "Входная дверь заперта", "Front door locked"},           // lock
    {0xe54a, "Стирка готова", "The laundry is done"},                 // local_laundry_service
    {0xe2b9, "Чайник вскипел", "The kettle has boiled"},              // kettle
    {0xec1e, "Шторы открыты", "The curtains are open"},               // curtains
    {0xf076, "В спальне 22°", "Bedroom at 22°"}};                     // thermostat
static const uint8_t MO_FACE_PAGES[4] = {MO_CLOCK, MO_DATE, MO_WX, MO_ORB};

struct MoT {             // a place of a picture (the design frame's px)
  float x, y, r, a;      // where, its radius, brightness
  float q0, q1, q2, q3;  // the kind's own: the orb's dot on the sphere; a drop's speed, phase, fall; a ray's angle…
  float ph1, ph2, ph3;   // its phases (alive: the jitter, the twinkle)
  uint8_t kind, k, sem, bl;  // MK_*; a drop's dot in its streak, a ray's number; MS_*; blinks (the colon)
  int16_t pid, pad;          // the dot on it (-1 — none)
};
struct MoG {
  uint32_t key, slot;  // what it is and where (kept if the next picture has it); its place in the layout
  uint16_t t0, n;      // its places
};
struct MoPic {
  MoT *t;
  MoG *g;
  int nt, ng;
};
struct MoP {               // a dot: what every frame reads (48 bytes: the pool is read through PSRAM's cache)
  float x, y, r, a, z;     // this frame (the design frame)
  float cr, cg, cb;        // its color, easing to its place's
  int16_t tg, src, host;   // its place now (pic << 12 | i; -1 — none: hidden); what it shows at rest (-1 — rides on host,
                           // unseen; -2 — stays as it is); the dot a hidden one rides on
  int16_t to, from;        // the flight: where to (-1 — fades where it is), the dot it comes out of (-1 — from itself)
  uint8_t fl, mode, leave, sem;  // the flight: 0 none, 1 waits, 2 flies; its place's MS_* (its color "by meaning")
  uint8_t cs, pad2;              // its color has settled for this stamp (MoRun cstamp): not worked out again
};
struct MoF {  // its flight (read only while it waits or flies)
  float t0, ts, dur;
  float fx, fy, fr, fa, fz, a0, r0, a1, r1, lx, ly, vx, vy, tx, ty, curl, bulge, lift, push;
};
struct MoDot {  // as drawn: middle × 2 (half a pixel, before the view), mask, brightness 0..15, RGB565
  int16_t x2, y2;
  uint8_t m, a;
  uint16_t c;
};
struct MoRun {
  MoPic pic[2];
  int cur;
  MoP *p;
  MoF *f;
  MoDot *now, *was;
  float *z;
  uint16_t *ord;
  float *bx, *by;
  uint8_t *b_first, *b_m;
  uint16_t *b_ofs, *b_idx;
  float *kv, *kt, *sx, *sy;  // matching: the keys, the new places' positions
  int16_t *iv, *it;
  uint8_t *used;
  HaloMask disc[MO_DISCS];
  // the settings as applied (from the layer, or a tap, or the command); the layer's as last seen (only its changes count:
  // a tap or the command holds until the layer says something new)
  int want, shown, wx, fly, dens, pal, replay, lwant, lwx, lfly;
  float life, speed;
  uint32_t col, col2, lseq;
  char text[MO_TXT], ltext[MO_TXT];
  float text_at;  // when the text last changed (a picture of text right after it: out of the orb)
  bool started, fresh;
  int nonce;
  // time
  float t, tb;  // the dots' time (rebased now and then), the animations' base
  uint32_t ms;
  float e;      // the orb's excitement (before it speaks)
  float lis, voice;  // the orb listening (0..1: held — Dot watch face) and the made-up voice it hears
  // Dot watch face: its page (MO_FACE_PAGES), the line shown (-1 — none) and the next one, held (listening), held
  // since the touch began (its release is no tap), a swipe its own; when the line goes back into the orb; the lines'
  // language (1 — English)
  int fpage, fmsg, fnext, lang;
  bool fhold, fheld, fswipe;
  float fmsg_at;
  int dir, pend_dir;  // the way the dots stream (a swipe: +1 — to the left, the right side first; −1; 0 — as ever)
  float yaw, cyw, syw, blink, sweep;
  int tour_i;
  float tour_at;
  int say;      // 0; 1 — going to the orb; 2 — excited, the text next
  float say_at;
  int sec, yday;
  // the frame onto the screen
  float sc, cx, cy;
  HaloView v;
  uint32_t vh;
  float box[4];
  int n_vis, n_fly;
  int pend, pend_pic;  // a picture built, its dots to match next frame (2)
  bool pend_local, pend_new;  // (new: built this very frame)
  uint8_t cstamp;  // the colors' stamp: a new palette, colors or picture — every dot's color worked out again
  int thin;  // a big flight: every other dot (2 — two in three) fades mid-way (as the orb's check mark — the drawing)
  uint32_t ap[5];  // the last new picture, µs: fixing refs, building it, keeping, matching, hiding (morph stat)
  int hi;  // dots ever used: 0 .. hi − 1 (the frame's loops stop there — hidden ones are taken from the start)
  uint32_t us[7], us_max[7], us_n;  // the update's parts, µs (morph stat): settings, the dots, their looks, damage, order,
                                    // bands, all
};

static float mo_lut[MO_LUT + 1];
static volatile uint32_t mo_cmd_seq;
static volatile int mo_cmd_pic = -1, mo_cmd_fly = -1, mo_cmd_wx = -1;  // the command's (-1 — not set; pic 6 — next)
static char mo_cmd_text[MO_TXT];
static volatile bool mo_cmd_say, mo_cmd_stat;
static volatile int mo_cmd_face;  // Dot watch face without a finger: 1 left (on), −1 right (back), 2 tap, 3 hold, 4 let go

static inline float mo_c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float mo_lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline int mo_round(float v) { return halo_floor(v + 0.5f); }
static inline float mo_mod(float t, float p) { return t - p * halo_floor(t * (1 / p)); }
// sin from a table (1024 steps, linear between): a few multiplies a call — the dots call it thousands of times a frame
static inline float mo_sin(float x) {
  const float f = x * (MO_LUT / (2 * HALO_PI));
  const int i = halo_floor(f);
  const float u = f - i;
  const int j = i & (MO_LUT - 1);
  return mo_lut[j] + (mo_lut[j + 1] - mo_lut[j]) * u;
}
static inline float mo_cos(float x) { return mo_sin(x + HALO_PI / 2); }
static inline float mo_ease(float u) {
  if (u < 0.5f) return 4 * u * u * u;
  const float v = 2 - 2 * u;
  return 1 - v * v * v * 0.5f;
}
static inline float mo_smooth(float a, float b, float u) {
  const float x = mo_c01((u - a) / (b - a));
  return x * x * (3 - 2 * x);
}
static inline float mo_wrap(float a) {  // into -π..π
  return a - 2 * HALO_PI * halo_floor((a + HALO_PI) * (1 / (2 * HALO_PI)));
}
static float mo_atan2(float y, float x) {  // ~0.005 rad (once a dot a flight, not a frame)
  const float ax = fabsf(x), ay = fabsf(y);
  if (ax < 1e-6f && ay < 1e-6f) return 0;
  const float a = ax > ay ? ay / ax : ax / ay, s = a * a;
  float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
  if (ay > ax) r = HALO_PI / 2 - r;
  if (x < 0) r = HALO_PI - r;
  return y < 0 ? -r : r;
}
static inline float mo_hash(uint32_t n) {
  n ^= n >> 16, n *= 0x7feb352du, n ^= n >> 15, n *= 0x846ca68bu, n ^= n >> 16;
  return (n >> 8) * (1.0f / 16777216);
}
static uint32_t mo_fnv(uint32_t h, int32_t v) { return (h ^ (uint32_t)v) * 16777619u; }
static inline MoT &mo_t(MoRun &M, int ref) { return M.pic[ref >> 12].t[ref & 4095]; }

static void mo_init() {
  static bool done;
  if (done) return;
  done = true;
  for (int i = 0; i <= MO_LUT; i++) mo_lut[i] = sinf(i * (2 * HALO_PI / MO_LUT));
}

// A disc, 4 bits a pixel, 4 × 4 samples a pixel (agent.h ag_mask)
static void mo_mask(HaloMask &m, int size) {
  const int MW = size + 3, bpr = (MW + 1) / 2;
  uint8_t *bits = (uint8_t *)heap_caps_calloc(MW * bpr + MW * 2, 1, MALLOC_CAP_SPIRAM);
  if (!bits) return;
  uint8_t *ext = bits + MW * bpr;
  const float c = MW / 2.0f, r = size / 2.0f;
  for (int y = 0; y < MW; y++) {
    int first = MW, last = -1;
    for (int x = 0; x < MW; x++) {
      int in = 0;
      for (int sy = 0; sy < 4; sy++)
        for (int sx = 0; sx < 4; sx++) {
          const float dx = x + (sx + 0.5f) / 4 - c, dy = y + (sy + 0.5f) / 4 - c;
          in += dx * dx + dy * dy <= r * r;
        }
      const int v = (in * 15 + 8) / 16;
      if (!v) continue;
      bits[y * bpr + x / 2] |= x & 1 ? v : v << 4;
      first = first < x ? first : x, last = last > x ? last : x;
    }
    ext[2 * y] = first > last ? 1 : first, ext[2 * y + 1] = first > last ? 0 : last;
  }
  m = {(int16_t)MW, (int16_t)MW, 0, 0, 0, bits, ext};
}

// ================= Where a place is now =================
struct MoL {
  float x, y, r, a, z;
};
static void mo_life(const MoRun &M, const MoT &T, float t, float k, MoL &L) {
  const float l = M.life * k;
  if (l <= 0) return;
  L.x += l * 1.2f * mo_sin(t * 1.3f + T.ph1), L.y += l * 1.2f * mo_sin(t * 1.1f + T.ph2);
  L.a *= 1 - l * 0.3f * (0.5f + 0.5f * mo_sin(t * 2.4f + T.ph3));
  const float d = (L.x - M.sweep) * (1 / 40.0f);
  float boost = 0;
  if (d > -2.2f && d < 2.2f) {  // (≈ e^(−d²))
    const float b = 1 - d * d * (1 / 4.84f);
    boost = b * b * b;
  }
  L.a = fminf(1, L.a + l * 0.5f * boost);
  L.r *= 1 + l * (0.07f * mo_sin(t * 1.8f + T.ph1) + 0.25f * boost);
}
static float mo_flash(float t) {
  const float u = mo_mod(t, 2.8f);
  return u < 0.07f ? 1 : u < 0.14f ? 0.2f : u < 0.22f ? 1 : u < 0.6f ? 0.15f + 0.6f * (1 - (u - 0.22f) * (1 / 0.38f)) : 0.12f;
}
// (alive = false: without its own shiver — a dot flying to it doesn't show it, and it saves five sines a dot a frame)
static void mo_live(const MoRun &M, const MoT &T, float t, MoL &L, bool alive = true) {
  switch (T.kind) {
    case MK_SPH: {
      const float x1 = T.q0 * M.cyw + T.q2 * M.syw, z1 = -T.q0 * M.syw + T.q2 * M.cyw;
      const float ct = 0.935897f, st = 0.352274f;  // (tilt 0.36 rad)
      const float y2 = T.q1 * ct - z1 * st, z2 = T.q1 * st + z1 * ct, f = (z2 + 1) / 2;
      const float w = mo_sin(T.q1 * 5.5f - t * 2.3f);
      float h = 0;
      if (w > 0) {
        const float w2 = w * w;
        h = w2 * w2 * w2 * 0.45f;
      }
      if (M.e > 0.01f) {
        const float q = mo_sin((1 - z2) * 9 - t * 8);
        if (q > 0) h += M.e * q * q * q * 0.8f;
      }
      if (M.lis > 0.01f) {  // listening (held): rings out of its middle, as loud as the voice (Agent's Listening)
        h *= 1 - M.lis;
        const float r = mo_sin((1 - z2) * 12 - t * 9);
        if (r > 0) h += M.lis * r * r * r * (0.35f + 0.9f * M.voice) * (z2 > 0 ? 1 : 0.3f);
      }
      const float R = 128, k = R * (1 + 0.02f * mo_sin(t * 1.6f) + 0.05f * M.e + 0.06f * M.lis) * (1 + 0.04f * h);
      L.x = MO_CX + x1 * k, L.y = MO_CY - y2 * k, L.z = z2;
      L.r = R * 0.03f * (0.5f + 0.62f * f) * (1 + 0.7f * h);
      L.a = fminf(1, (0.16f + 0.84f * f * halo_sqrt(halo_sqrt(f))) * 0.95f + 0.5f * h + 0.12f * M.lis);
      return;
    }
    case MK_RAIN: {
      const float u = mo_mod(t * T.q0 + T.q1, T.q2), v = u - T.k * 7;
      L.x = T.x - v * 0.2f, L.y = T.y + v, L.z = 1, L.r = 2.8f - T.k * 0.5f;
      L.a = T.a * (1 - T.k * 0.3f) * mo_c01(v * (1 / 12.0f)) * mo_c01((T.q2 - u) * (1 / 20.0f));
      return;
    }
    case MK_SNOW: {
      const float u = mo_mod(t * T.q0 + T.q1, T.q2);
      L.x = T.x + 7 * mo_sin(t * 1.3f + T.ph1), L.y = T.y + u, L.z = 1, L.r = T.r * (1 + 0.12f * mo_sin(t * 2 + T.ph2));
      L.a = T.a * mo_c01(u * 0.1f) * mo_c01((T.q2 - u) * (1 / 18.0f));
      return;
    }
    case MK_RAY: {
      const float ang = T.q0 + t * 0.22f, rad = T.q1 * (1 + 0.07f * mo_sin(t * 3 + T.k * 1.7f));
      L.x = T.q2 + mo_cos(ang) * rad, L.y = T.q3 + mo_sin(ang) * rad, L.z = 1, L.r = T.r;
      L.a = T.a * (0.72f + 0.28f * mo_sin(t * 2.6f + T.k));
      return;
    }
    case MK_BOLT:
      L.x = T.x, L.y = T.y, L.z = 1, L.r = T.r, L.a = T.a * mo_flash(t);
      return;
    case MK_SUN: {
      const float s = 1 + 0.035f * mo_sin(t * 2);
      L.x = T.q0 + T.q2 * s, L.y = T.q1 + T.q3 * s, L.z = 1, L.r = T.r, L.a = T.a;
      if (alive) mo_life(M, T, t, 0.6f, L);
      return;
    }
    case MK_CLOUD:
      L.x = T.x + 3 * mo_sin(t * 0.7f), L.y = T.y + 2.2f * mo_sin(t * 1.3f), L.z = 1, L.r = T.r, L.a = T.a;
      if (alive) mo_life(M, T, t, 0.5f, L);
      return;
    default:
      L.x = T.x, L.y = T.y, L.z = 1, L.r = T.r, L.a = T.a * (T.bl ? M.blink : 1);
      if (alive) mo_life(M, T, t, 1, L);
      return;
  }
}

// ================= Pictures =================
struct MoB {  // a picture being built
  MoRun *M;
  MoPic *P;
  int pic;
  float sk;      // the grid's step × (sparser while it has too many)
  uint32_t salt; // the replay count: another key — the same picture flows again
};
static MoG *mo_group(MoB &b, uint32_t key, uint32_t slot) {
  if (b.P->ng >= MO_GR) return nullptr;
  MoG &g = b.P->g[b.P->ng++];
  g = {mo_fnv(key, b.salt), mo_fnv(slot, b.salt), (uint16_t)b.P->nt, 0};
  return &g;
}
static MoT *mo_add(MoB &b, MoG *g, float x, float y, float r, float a, uint8_t kind, uint8_t sem) {
  if (!g || b.P->nt >= MO_TG) return nullptr;
  MoT &T = b.P->t[b.P->nt++];
  const uint32_t h = (uint32_t)(int32_t)(x * 8) * 73856093u ^ (uint32_t)(int32_t)(y * 8) * 19349663u ^ g->n * 83492791u;
  T = {x, y, r, a, 0, 0, 0, 0, mo_hash(h) * 2 * HALO_PI, mo_hash(h + 1) * 2 * HALO_PI, mo_hash(h + 2) * 2 * HALO_PI,
       kind, 0, sem, 0, -1, 0};
  g->n++;
  return &T;
}
static inline float mo_step(const MoB &b, float em) {
  const float s = em * (1 / 16.0f);
  return (s < 4.0f ? 4.0f : s > 9 ? 9 : s) / MO_DENS[b.M->dens] * b.sk;
}
static float mo_adv(const HaloFont *f, uint32_t code, float em) {
  const HaloMask *m = f ? halo_glyph(*f, code) : nullptr;
  return m ? m->adv * em / f->size : em * 0.3f;
}
static float mo_width(const HaloFont *f, const char *s, float em) {
  float w = 0;
  while (*s) w += mo_adv(f, halo_utf8_next(s), em);
  return w;
}
static float mo_cell(const HaloFont *f, float em) {  // a digit's cell: the widest digit (the others stay when one changes)
  float w = 0;
  for (uint32_t c = '0'; c <= '9'; c++) w = fmaxf(w, mo_adv(f, c, em));
  return w;
}
// A glyph's places: the mask sampled (5 taps) on the grid; a group of its own (key — what and where, slot — where)
static void mo_glyph(MoB &b, const HaloFont *f, uint32_t code, float px, float base, float em, float a, uint8_t sem,
                     uint8_t bl, uint32_t slot) {
  const HaloMask *m = f ? halo_glyph(*f, code) : nullptr;
  if (!m || !m->bits || m->w <= 0) return;
  const float g = em / f->size, step = mo_step(b, em), rowH = step * 0.866f, rd = step * 0.38f, o = step * 0.22f / g;
  const float X0 = px + m->ox * g, Y0 = base - f->ascent * g + m->oy * g, ig = 1 / g, ir = 1 / rowH, is = 1 / step;
  uint32_t key = mo_fnv(mo_fnv(mo_fnv(2166136261u, code), mo_round(px * 4)), mo_round(base * 4));
  key = mo_fnv(mo_fnv(key, (int32_t)(em * 16)), (int32_t)(step * 100));
  MoG *G = mo_group(b, key, slot);
  if (!G) return;
  const int bpr = (m->w + 1) / 2;
  auto A = [&](float u, float v) -> int {
    const int x = mo_round(u), y = mo_round(v);
    if (x < 0 || y < 0 || x >= m->w || y >= m->h) return 0;
    const uint8_t q = m->bits[y * bpr + x / 2];
    return x & 1 ? q & 15 : q >> 4;
  };
  const int j0 = halo_floor(Y0 * ir) + 1, j1 = halo_floor((Y0 + m->h * g) * ir);
  for (int j = j0; j <= j1; j++) {
    const float y = j * rowH, sh = (j & 1) ? step / 2 : 0, v = (y - Y0) * ig;
    const int i0 = halo_floor((X0 - sh) * is) + 1, i1 = halo_floor((X0 + m->w * g - sh) * is);
    for (int i = i0; i <= i1; i++) {
      const float x = i * step + sh, u = (x - X0) * ig;
      const int s = 2 * A(u, v) + A(u - o, v) + A(u + o, v) + A(u, v - o) + A(u, v + o);
      const float cov = s * (1 / 90.0f);
      if (cov <= 0.32f) continue;
      const float c = cov > 1 ? 1 : cov;
      MoT *T = mo_add(b, G, x, y, rd * (0.6f + 0.4f * c), a * (0.78f + 0.22f * c), MK_TXT, sem);
      if (T) T->bl = bl;
    }
  }
}
// A line of text, its glyphs from x (each a group at slot base + its number)
static float mo_line(MoB &b, const HaloFont *f, const char *s, float x, float base, float em, float a, uint8_t sem,
                     uint32_t slot) {
  for (int k = 0; *s; k++) {
    const uint32_t c = halo_utf8_next(s);
    if (c != ' ') mo_glyph(b, f, c, x, base, em, a, sem, 0, mo_fnv(slot, k));
    x += mo_adv(f, c, em);
  }
  return x;
}
// Digits in cells of one width (so the others stay put when one changes); ':' — blinking
static float mo_cells(MoB &b, const HaloFont *f, const char *s, float x, float base, float em, float a, uint8_t sem,
                      uint32_t slot) {
  const float cell = mo_cell(f, em);
  for (int k = 0; *s; k++) {
    const uint32_t c = halo_utf8_next(s);
    const float w = mo_adv(f, c, em), cw = c >= '0' && c <= '9' ? cell : w;
    mo_glyph(b, f, c, x + (cw - w) / 2, base, em, a, sem, c == ':', mo_fnv(slot, k));
    x += cw;
  }
  return x;
}
static float mo_cells_w(const HaloFont *f, const char *s, float em) {
  const float cell = mo_cell(f, em);
  float w = 0;
  while (*s) {
    const uint32_t c = halo_utf8_next(s);
    w += c >= '0' && c <= '9' ? cell : mo_adv(f, c, em);
  }
  return w;
}
static float mo_cap(const HaloFont *f, float em) {  // the digits' height
  const HaloMask *m = f ? halo_glyph(*f, '0') : nullptr;
  return m ? (f->ascent - m->oy) * em / f->size : em * 0.72f;
}

static void mo_pic_orb(MoB &b) {
  const int n = MO_SPH_N[b.M->dens];
  MoG *G = mo_group(b, 0x5a1 + n, 0x5a1);
  for (int i = 0; i < n; i++) {
    const float y = 1 - 2 * (i + 0.5f) / n, r = halo_sqrt(1 - y * y), ph = mo_mod(i * 2.399963f, 2 * HALO_PI);
    MoT *T = mo_add(b, G, 0, 0, 0, 1, MK_SPH, MS_SPHERE);
    if (T) T->q0 = cosf(ph) * r, T->q1 = y, T->q2 = sinf(ph) * r;
  }
}
static bool mo_now(struct tm &t) {
  if (!halo_clock_valid()) return false;
  const time_t now = time(nullptr) + fc_offset;
  localtime_r(&now, &t);
  return true;
}
static void mo_pic_clock(MoB &b, const FaceLayer &L) {
  struct tm t;
  if (!mo_now(t)) memset(&t, 0, sizeof t);
  char hm[8], ss[4];
  snprintf(hm, sizeof hm, "%02d:%02d", fc_shown_hour(t.tm_hour), t.tm_min), snprintf(ss, sizeof ss, "%02d", t.tm_sec);
  const float E1 = 122, E2 = 54, gap = 14;
  const float w1 = mo_cells_w(L.font2, hm, E1), w2 = mo_cells_w(L.font2, ss, E2), x0 = MO_CX - (w1 + gap + w2) / 2;
  const float base = MO_CY + mo_cap(L.font2, E1) / 2;
  mo_cells(b, L.font2, hm, x0, base, E1, 1, MS_NONE, 0xc10c);
  mo_cells(b, L.font2, ss, x0 + w1 + gap, base, E2, 0.92f, MS_SEC, 0xc5ec);
}
static void mo_pic_date(MoB &b, const FaceLayer &L) {
  struct tm t;
  if (!mo_now(t)) memset(&t, 0, sizeof t), t.tm_mday = 1;
  char day[4];
  snprintf(day, sizeof day, "%d", t.tm_mday);
  const char *month = TR(FL_MORPH, MO_MONTHS[t.tm_mon % 12], MO_MONTHS_RU[t.tm_mon % 12]),
             *wd = TR(FL_MORPH, MO_DAYS[t.tm_wday % 7], MO_DAYS_RU[t.tm_wday % 7]);
  const char *m0 = month;
  const uint32_t first = halo_utf8_next(m0);  // (the month's first letter: UTF-8, Cyrillic two bytes)
  // (the month and the day in the digits' font — lighter than the letters', as the page had them; a font2 from before
  // 27 Nov 2026 has no letters, one without Cyrillic none of the Russian: then the letters' font)
  const HaloFont *DF = L.font2 && halo_glyph(*L.font2, 'a') && halo_glyph(*L.font2, first) ? L.font2 : L.font;
  float E1 = 150, E2 = 50, E3 = 40, gap = 22;
  float wD = mo_cells_w(L.font2, day, E1), wR = fmaxf(mo_width(DF, month, E2), mo_width(DF, wd, E3));
  if (wD + gap + wR > 440) {
    const float k = 440 / (wD + gap + wR);
    E1 = mo_round(E1 * k), E2 = mo_round(E2 * k), E3 = mo_round(E3 * k), gap = mo_round(gap * k);
    wD = mo_cells_w(L.font2, day, E1), wR = fmaxf(mo_width(DF, month, E2), mo_width(DF, wd, E3));
  }
  const float x0 = MO_CX - (wD + gap + wR) / 2, cap = mo_cap(L.font2, E1), base = MO_CY + cap / 2, top = base - cap;
  mo_cells(b, L.font2, day, x0, base, E1, 1, MS_NONE, 0xda7);
  // the month's top at the day's top (its tallest letter: the font's ascent less the "M" or "J" top)
  const HaloMask *m = DF ? halo_glyph(*DF, first) : nullptr;
  const float asc = m && DF ? (DF->ascent - m->oy) * E2 / DF->size : E2 * 0.72f;
  mo_line(b, DF, month, x0 + wD + gap, top + asc + 2, E2, 1, MS_NONE, 0x307);
  mo_line(b, DF, wd, x0 + wD + gap, base, E3, 0.62f, MS_DIM, 0x3d4);
}
static float mo_sd_circle(float x, float y, float cx, float cy, float r) { return halo_sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r; }
static float mo_sd_cloud(float x, float y, float cx, float cy) {
  float d = mo_sd_circle(x, y, cx - 38, cy + 4, 27);
  d = fminf(d, mo_sd_circle(x, y, cx - 4, cy - 16, 38));
  d = fminf(d, mo_sd_circle(x, y, cx + 36, cy, 30));
  // the rounded box (cx − 66 .. cx + 66, cy − 2 .. cy + 36, r 19)
  const float hx = 66 - 19, hy = 19 - 19, qx = fabsf(x - cx) - hx, qy = fabsf(y - (cy + 17)) - hy;
  const float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
  d = fminf(d, halo_sqrt(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - 19);
  return d;
}
// A shape's places on the grid: sd(x, y) < 0 inside (coverage from how far in)
template <class F> static void mo_shape(MoB &b, MoG *G, float x0, float y0, float x1, float y1, float step, uint8_t kind,
                                        uint8_t sem, float a, F sd) {
  const float rowH = step * 0.866f, rd = step * 0.4f;
  for (int j = halo_floor(y0 / rowH) + 1; j * rowH <= y1; j++) {
    const float y = j * rowH, sh = (j & 1) ? step / 2 : 0;
    for (int i = halo_floor((x0 - sh) / step) + 1; i * step + sh <= x1; i++) {
      const float x = i * step + sh, cov = mo_c01(0.5f - sd(x, y) * 1.2f / step);
      if (cov > 0.32f) mo_add(b, G, x, y, rd * (0.6f + 0.4f * cov), a, kind, sem);
    }
  }
}
static void mo_drops(MoB &b, MoG *G, int n, float x0, float x1, float y, uint32_t seed) {
  for (int i = 0; i < n; i++) {
    const float x = mo_lerp(x0, x1, n > 1 ? (float)i / (n - 1) : 0.5f) + (mo_hash(seed + i * 3) - 0.5f) * 6;
    const float sp = 95 + mo_hash(seed + i * 3 + 1) * 30, ph = mo_hash(seed + i * 3 + 2) * 64;
    for (int k = 0; k < 3; k++) {
      MoT *T = mo_add(b, G, x, y, 2.8f, 1, MK_RAIN, MS_DROP);
      if (T) T->k = k, T->q0 = sp, T->q1 = ph, T->q2 = 64;
    }
  }
}
static void mo_pic_weather(MoB &b, const FaceLayer &L, int v) {
  const float em = 124, base = 158;
  const char *str = MO_WX_TEMP[v & 3];
  const float w = mo_cells_w(L.font2, str, em);
  mo_cells(b, L.font2, str, MO_CX - w / 2 + 8, base, em, 1, MS_NONE, 0x7e3);
  const float st = 6.4f / MO_DENS[b.M->dens] * b.sk, icx = MO_CX, icy = 252;
  if (v == 1) {  // the sun: a disc and twelve rays
    const float cy = icy - 4, R = 34;
    MoG *G = mo_group(b, mo_fnv(0x5u, (int32_t)(st * 100)), 0x1c0);
    mo_shape(b, G, icx - R - 4, cy - R - 4, icx + R + 4, cy + R + 4, st, MK_SUN, MS_SUN, 0.98f,
             [&](float x, float y) { return mo_sd_circle(x, y, icx, cy, R); });
    if (G)
      for (int k = G->t0; k < G->t0 + G->n; k++) {
        MoT &T = b.P->t[k];
        T.q0 = icx, T.q1 = cy, T.q2 = T.x - icx, T.q3 = T.y - cy;
      }
    MoG *Rg = mo_group(b, 0x2a7, 0xf0);
    for (int j = 0; j < 12; j++)
      for (int k = 0; k < 3; k++) {
        MoT *T = mo_add(b, Rg, icx, cy, 2.6f - k * 0.3f, 0.95f - k * 0.2f, MK_RAY, MS_RAY);
        if (T) T->k = j, T->q0 = j / 12.0f * 2 * HALO_PI, T->q1 = 50 + k * 8, T->q2 = icx, T->q3 = cy;
      }
    return;
  }
  MoG *G = mo_group(b, mo_fnv(0xc1u, (int32_t)(st * 100)), 0x1c0);
  mo_shape(b, G, icx - 74, icy - 62, icx + 76, icy + 44, st, MK_CLOUD, MS_CLOUD, 0.95f,
           [&](float x, float y) { return mo_sd_cloud(x, y, icx, icy); });
  MoG *F = mo_group(b, 0xf000 + v, 0xf0);
  if (v == 0) mo_drops(b, F, 12, icx - 54, icx + 52, icy + 30, 101);
  if (v == 2)
    for (int i = 0; i < 11; i++) {
      MoT *T = mo_add(b, F, mo_lerp(icx - 54, icx + 54, i / 10.0f) + (mo_hash(300 + i) - 0.5f) * 8, icy + 28, 3.1f, 0.95f, MK_SNOW, MS_FLAKE);
      if (T) T->q0 = 26 + mo_hash(320 + i) * 16, T->q1 = mo_hash(340 + i) * 76, T->q2 = 76;
    }
  if (v == 3) {
    mo_drops(b, F, 3, icx - 56, icx - 30, icy + 30, 401), mo_drops(b, F, 3, icx + 30, icx + 56, icy + 30, 421);
    const float P[4][2] = {{icx + 8, icy + 24}, {icx - 10, icy + 56}, {icx + 8, icy + 56}, {icx - 8, icy + 94}};
    for (int s = 0; s < 3; s++) {
      const float dx = P[s + 1][0] - P[s][0], dy = P[s + 1][1] - P[s][1];
      const int n = mo_round(halo_sqrt(dx * dx + dy * dy) / 6) < 1 ? 1 : mo_round(halo_sqrt(dx * dx + dy * dy) / 6);
      for (int i = s ? 1 : 0; i <= n; i++) mo_add(b, F, P[s][0] + dx * i / n, P[s][1] + dy * i / n, 2.7f, 1, MK_BOLT, MS_BOLT);
    }
  }
}
// Text in a box: the words and their widths at 1 px (a width grows with the size), the biggest size it fits at wrapped
// at spaces (a word wider than the box — smaller), fewer lines while their size is within 85 % of the biggest ("как"
// alone on a line of "Привет, как дела?" read badly); measured once (mo_fit), then put at a middle (mo_place)
struct MoFit {
  const char *str;
  int nw, nl;
  float em;
};
static uint16_t mo_w0[64], mo_wn[64];
static float mo_w1[64];
static uint8_t mo_brk[64];  // a word that starts a line
static MoFit mo_fit(const HaloFont *f, const char *str, float maxW, float maxH, float emMax, float emMin, int maxL) {
  MoFit F{str && *str ? str : "…", 0, 0, emMin};
  for (const char *s = F.str; *s && F.nw < 64;) {
    while (*s == ' ') s++;
    const char *e = s;
    while (*e && *e != ' ') e++;
    if (e == s) break;
    mo_w0[F.nw] = s - F.str, mo_wn[F.nw] = e - s, mo_w1[F.nw] = 0;
    for (const char *c = s; c < e;) mo_w1[F.nw] += mo_adv(f, halo_utf8_next(c), 1);
    F.nw++, s = e;
  }
  const float sp1 = mo_adv(f, ' ', 1);
  auto wrap = [&](float e, bool all = false) {  // (the lines a size needs; -1 — it doesn't fit)
    int nl = 0;
    float lw = 0;
    for (int i = 0; i < F.nw; i++) {
      const float ww = mo_w1[i] * e;
      if (ww > maxW && !all) return -1;
      if (i && lw + sp1 * e + ww <= maxW) {
        lw += sp1 * e + ww, mo_brk[i] = 0;
        continue;
      }
      mo_brk[i] = 1, lw = ww;
      if (++nl > maxL && !all) return -1;
    }
    return nl * e * 1.1f <= maxH ? nl : -1;
  };
  float best[6] = {0, 0, 0, 0, 0, 0}, top = 0;
  for (float e = emMax; e >= emMin; e -= 2) {
    const int n = wrap(e);
    if (n > 0 && n <= 5 && !best[n]) best[n] = e, top = fmaxf(top, e);
  }
  for (int n = 1; n <= 5; n++)
    if (best[n] && best[n] >= top * 0.85f) {
      F.em = best[n];
      break;
    }
  if (wrap(F.em) < 0 && (wrap(F.em, true), true))  // (nothing fits — a word wider than a line too: the smallest, cut at its lines)
    for (int i = 0, n = 0; i < F.nw; i++) n += mo_brk[i], mo_brk[i] = mo_brk[i] && n <= maxL;
  for (int i = 0; i < F.nw; i++) F.nl += mo_brk[i];
  if (F.nl > maxL) F.nl = maxL;
  return F;
}
static void mo_place(MoB &b, const HaloFont *f, const MoFit &F, float cy, uint32_t slot) {
  const float em = F.em, lh = em * 1.1f, blockH = F.nl * lh;
  char line[MO_TXT];
  line[0] = 0;
  for (int i = 0, ln = -1; i <= F.nw; i++) {
    if (i == F.nw || mo_brk[i]) {
      if (ln >= 0 && ln < F.nl) {
        const float x0 = MO_CX - mo_width(f, line, em) / 2, base = cy - blockH / 2 + ln * lh + lh * 0.5f + em * 0.35f;
        mo_line(b, f, line, x0, base, em, 1, MS_NONE, mo_fnv(slot, ln));
      }
      if (i == F.nw) break;
      ln++, line[0] = 0;
    }
    const size_t at = strlen(line);
    if (at) strlcat(line, " ", MO_TXT);
    const size_t room = MO_TXT - 1 - strlen(line), n = mo_wn[i] < room ? mo_wn[i] : room;
    memcpy(line + strlen(line), F.str + mo_w0[i], n), line[at + (at ? 1 : 0) + n] = 0;
  }
}
static void mo_pic_text(MoB &b, const FaceLayer &L, const char *str) {
  mo_place(b, L.font, mo_fit(L.font, str, 440, 286, 112, 26, 5), MO_CY, 0x7e7);
}
// Dot watch face's line: its icon (font3) over its words, the two as one block in the middle
static void mo_pic_home(MoB &b, const FaceLayer &L, int i) {
  const MoHomeLine &H = MO_HOME_LINES[(i < 0 ? 0 : i) % 10];
  const float IEM = 150, GAP = 24;
  const HaloFont *I = L.font3;
  const HaloMask *m = I ? halo_glyph(*I, H.code) : nullptr;
  const float g = I ? IEM / I->size : 1, ih = m ? m->h * g : 0;
  const MoFit F = mo_fit(L.font, b.M->lang ? H.en : H.ru, 440, 128, 64, 30, 2);
  const float th = F.nl * F.em * 1.1f, top = MO_CY - (ih + (m ? GAP : 0) + th) / 2;
  if (m) mo_glyph(b, I, H.code, MO_CX - m->w * g / 2 - m->ox * g, top + (I->ascent - m->oy) * g, IEM, 1,
                  MS_HOME + (i < 0 ? 0 : i) % 10, 0, 0x1c4);
  mo_place(b, L.font, F, top + ih + (m ? GAP : 0) + th / 2, 0x7e8);
}
static void mo_build(MoRun &M, const FaceLayer &L, int pic, int nb) {
  MoB b{&M, &M.pic[nb], pic, 1, (uint32_t)M.nonce * 2654435761u};
  for (int tries = 0; tries < 12; tries++) {
    b.P->nt = b.P->ng = 0;
    switch (pic) {
      case MO_CLOCK: mo_pic_clock(b, L); break;
      case MO_DATE: mo_pic_date(b, L); break;
      case MO_WX: mo_pic_weather(b, L, M.wx); break;
      case MO_TEXT: mo_pic_text(b, L, M.text); break;
      case MO_HOME: mo_pic_home(b, L, M.fmsg); break;
      default: mo_pic_orb(b);
    }
    if (b.P->nt <= MO_CAP || pic == MO_ORB) break;
    b.sk *= 1.12f;
  }
}

// ================= A new picture: the dots matched to it =================
// The order of n keys (into ord): counted into 1024 bins between the least and the most — two passes, no comparing
// (qsort took ~5 ms for 700 dots on the board: a call a comparison, its keys through PSRAM)
static uint16_t mo_bins[1025];
static void mo_order(const float *key, int16_t *ord, int n) {
  if (n <= 0) return;
  float lo = key[0], hi = key[0];
  for (int i = 1; i < n; i++) lo = fminf(lo, key[i]), hi = fmaxf(hi, key[i]);
  const float k = hi > lo ? 1023.0f / (hi - lo) : 0;
  memset(mo_bins, 0, sizeof mo_bins);
  for (int i = 0; i < n; i++) mo_bins[(int)((key[i] - lo) * k) + 1]++;
  for (int b = 1; b <= 1024; b++) mo_bins[b] += mo_bins[b - 1];
  for (int i = 0; i < n; i++) ord[mo_bins[(int)((key[i] - lo) * k)]++] = i;
}
static void mo_fly(MoRun &M, int pid, int ref, float delay, int from, bool leave, float D, float vx, float vy, float tx,
                   float ty, bool local) {
  MoP &p = M.p[pid];
  MoF &f = M.f[pid];
  const bool going = p.fl == 2;
  if (leave) p.tg = -1;
  else p.tg = ref, mo_t(M, ref).pid = pid;
  if (ref >= 0) p.sem = mo_t(M, ref).sem;
  if (pid >= M.hi) M.hi = pid + 1;
  if (going) p.src = -2;                     // (it goes on from where it is: at once)
  if (from >= 0 && p.a > 0.05f) from = -1;   // (a dot still seen comes from where it is)
  const float r = mo_hash(pid * 7919u + M.nonce * 104729u + (uint32_t)(M.t * 1000));
  p.fl = 1, p.mode = ref < 0 ? MO_WAVE : M.fly, p.leave = leave, p.to = ref, p.from = from;
  f.t0 = M.t + (going ? 0 : delay);
  f.dur = D * (M.fly == MO_SWARM ? 1.1f + 0.3f * r : M.fly == MO_BURST ? 1.1f : 1);
  f.vx = vx, f.vy = vy, f.tx = tx, f.ty = ty;
  f.curl = (mo_hash(pid * 31u + 7) - 0.5f) * 2, f.bulge = (0.6f + 0.8f * r) * (local ? 0.35f : 1);
  f.lift = (20 + 25 * mo_hash(pid * 13u + 5)) * (local ? 0.4f : 1);
  f.push = local ? 0 : M.dir * (30 + 30 * mo_hash(pid * 17u + 11));  // (a swipe: the dots drift the finger's way)
}
// The dots V (pids, m) onto the places T (indices in picture nb, n): sorted the same way (the flight's own: around the
// middle, left to right, at random), matched by rank; extra places — dots out of the neighbours; extra dots — leave
static void mo_match(MoRun &M, int nb, int16_t *V, int m, int16_t *T, int n, bool local) {
  const float D = (local ? 0.62f : 1.05f) / M.speed;
  if (!n) {
    for (int j = 0; j < m; j++) mo_fly(M, V[j], -1, 0, -1, true, 0.5f / M.speed, 0, 0, 0, 0, local);
    return;
  }
  float tx = 0, ty = 0, vx = 0, vy = 0, minX = 1e9f, maxX = -1e9f;
  for (int i = 0; i < n; i++) {
    MoL L;
    mo_live(M, M.pic[nb].t[T[i]], M.t + M.tb, L);
    M.sx[i] = L.x, M.sy[i] = L.y, tx += L.x, ty += L.y;
    minX = fminf(minX, L.x), maxX = fmaxf(maxX, L.x);
  }
  tx /= n, ty /= n;
  for (int j = 0; j < m; j++) vx += M.p[V[j]].x, vy += M.p[V[j]].y;
  if (m) vx /= m, vy /= m;
  else vx = tx, vy = ty;
  const int fly = M.fly;
  auto key = [&](float x, float y, float cx, float cy, uint32_t salt) {
    return fly == MO_WAVE ? x + 0.04f * y : fly == MO_SWARM ? mo_hash(salt) : mo_atan2(y - cy, x - cx);
  };
  for (int i = 0; i < n; i++) M.kt[i] = key(M.sx[i], M.sy[i], tx, ty, i * 2654435761u + M.nonce + (uint32_t)(M.t * 977));
  for (int j = 0; j < m; j++) M.kv[j] = key(M.p[V[j]].x, M.p[V[j]].y, vx, vy, j * 40503u + 17 + (uint32_t)(M.t * 977));
  mo_order(M.kt, M.it, n), mo_order(M.kv, M.iv, m);
  const float span = maxX - minX > 1 ? maxX - minX : 1, dk = local ? 0.4f : 1;
  auto at = [&](int i) { return i; };  // (a rank → its place's rank)
  auto delay = [&](int i) {
    const int q = M.it[at(i)];
    switch (fly) {
      case MO_WAVE: return dk * 0.5f * (M.dir > 0 ? maxX - M.sx[q] : M.sx[q] - minX) / span;  // (a swipe: its way)
      case MO_SWARM: return dk * 0.38f * mo_hash(i * 2246822519u + M.nonce);
      default: return dk * 0.08f * mo_hash(i * 3266489917u + M.nonce);
    }
  };
  auto ref = [&](int i) { return nb << 12 | T[M.it[at(i)]]; };
  if (m >= n) {
    memset(M.used, 0, m);
    for (int i = 0; i < n; i++) {
      const int j = (int)((i + 0.5f) * m / n);
      M.used[j] = 1, mo_fly(M, V[M.iv[j]], ref(i), delay(i), -1, false, D, vx, vy, tx, ty, local);
    }
    for (int j = 0; j < m; j++)
      if (!M.used[j]) {
        const int i = (int)((float)j * n / m) < n - 1 ? (int)((float)j * n / m) : n - 1;
        mo_fly(M, V[M.iv[j]], ref(i), delay(i), -1, true, D, vx, vy, tx, ty, local);
      }
    return;
  }
  memset(M.used, 0, n);
  for (int j = 0; j < m; j++) {
    const int i = (int)((j + 0.5f) * n / m);
    M.used[i] = 1, mo_fly(M, V[M.iv[j]], ref(i), delay(i), -1, false, D, vx, vy, tx, ty, local);
  }
  // the extra places: hidden dots, out of the neighbour in the old picture (idle hidden ones first)
  for (int pass = 0, g = 0; pass < 2; pass++, g = 0)
    for (int i = 0; i < n; i++) {
      if (M.used[i]) continue;
      while (g < MO_MAX && !(M.p[g].tg < 0 && (pass || !M.p[g].fl))) g++;
      if (g >= MO_MAX) break;
      const int from = m ? V[M.iv[(int)((float)i * m / n) < m - 1 ? (int)((float)i * m / n) : m - 1]] : -1;
      M.used[i] = 1, mo_fly(M, g, ref(i), delay(i), from, false, D, vx, vy, tx, ty, local);
      g++;
    }
}
// A new picture in two frames (each ~3 ms on the board — together they made one frame late): this one fixes who looks at
// the buffer about to be written over and builds the picture there; the next one matches the dots to it (mo_apply_match)
static void mo_apply(MoRun &M, const FaceLayer &L, int pic, bool local, int dir) {
  const int nb = M.cur ^ 1;
  uint32_t ta[3];
  ta[0] = micros();
  // Who still looks at the picture about to be written over: a dot waiting there — off now from where it is; a dot
  // leaving into one of its places — fades where it is
  for (int k = 0; k < MO_MAX; k++) {
    MoP &p = M.p[k];
    if (p.src >= 0 && (p.src >> 12) == nb) {
      if (p.fl == 1) M.f[k].t0 = M.t;
      p.src = -2;
    }
    if (p.fl && p.to >= 0 && (p.to >> 12) == nb) p.to = -1;
    if (p.tg >= 0 && (p.tg >> 12) == nb) p.tg = -1;  // (cannot be: a place is always the current picture's)
  }
  ta[1] = micros();
  mo_build(M, L, pic, nb);
  ta[2] = micros();
  M.pend = 2, M.pend_pic = pic, M.pend_local = local, M.pend_new = true, M.pend_dir = dir;
  if (!local) M.ap[0] = ta[1] - ta[0], M.ap[1] = ta[2] - ta[1];
}
static void mo_apply_match(MoRun &M) {
  const int nb = M.cur ^ 1, ob = M.cur, pic = M.pend_pic;
  const bool local = M.pend_local;
  M.pend = 0, M.dir = M.pend_dir;
  if (!local && M.started) halo_heavy();  // (a whole picture flies: no stutter at its start)
  uint32_t ta[6];
  ta[2] = micros();
  MoPic &N = M.pic[nb], &O = M.pic[ob];
  for (int i = 0; i < N.nt; i++) N.t[i].pid = -1;
  // Groups both pictures have: their dots stay (their places, refs moved to the new picture)
  static uint8_t kept_old[MO_GR], kept_new[MO_GR];
  memset(kept_old, 0, sizeof kept_old), memset(kept_new, 0, sizeof kept_new);
  for (int a = 0; a < N.ng; a++)
    for (int c = 0; c < O.ng; c++) {
      if (kept_old[c] || O.g[c].key != N.g[a].key || O.g[c].n != N.g[a].n) continue;
      kept_old[c] = kept_new[a] = 1;
      for (int q = 0; q < N.g[a].n; q++) {
        const int oi = O.g[c].t0 + q, ni = N.g[a].t0 + q, pid = O.t[oi].pid;
        O.t[oi].pid = -1, N.t[ni].pid = pid;
        if (pid < 0) continue;
        MoP &p = M.p[pid];
        const int oref = ob << 12 | oi, nref = nb << 12 | ni;
        if (p.tg == oref) p.tg = nref;
        if (p.src == oref) p.src = nref;
        if (p.to == oref) p.to = nref;
      }
      break;
    }
  ta[3] = micros();
  // The rest: slot by slot (a digit of the clock with its new self), then all that is left together
  int16_t *V = (int16_t *)M.b_idx, *T = V + MO_MAX;  // (scratch: the bands are laid out again after this)
  bool done_new[MO_GR];
  memset(done_new, 0, sizeof done_new);
  for (int a = 0; a < N.ng; a++) {
    if (kept_new[a]) continue;
    int m = 0, n = 0;
    for (int c = 0; c < O.ng; c++)
      if (!kept_old[c] && O.g[c].slot == N.g[a].slot) {
        for (int q = O.g[c].t0; q < O.g[c].t0 + O.g[c].n; q++)
          if (O.t[q].pid >= 0) V[m++] = O.t[q].pid, O.t[q].pid = -1;
        kept_old[c] = 2;
      }
    if (!m) continue;
    for (int q = N.g[a].t0; q < N.g[a].t0 + N.g[a].n; q++) T[n++] = q;
    done_new[a] = true;
    mo_match(M, nb, V, m, T, n, local);
  }
  int m = 0, n = 0;
  for (int c = 0; c < O.ng; c++)
    if (!kept_old[c])
      for (int q = O.g[c].t0; q < O.g[c].t0 + O.g[c].n; q++)
        if (O.t[q].pid >= 0) V[m++] = O.t[q].pid, O.t[q].pid = -1;
  for (int a = 0; a < N.ng; a++)
    if (!kept_new[a] && !done_new[a])
      for (int q = N.g[a].t0; q < N.g[a].t0 + N.g[a].n; q++) T[n++] = q;
  if (m || n) mo_match(M, nb, V, m, T, n, local);
  {
    int seen = 0;  // (the dots in the air: the old picture's and the new one's)
    for (int k = 0; k < M.hi; k++) seen += M.p[k].fl != 0;
    M.thin = seen > 600 ? 2 : seen > 380 ? 1 : 0;
  }
  M.cur = nb, M.shown = pic, M.cstamp++;
  ta[4] = micros();
  // idle hidden dots ride inside the picture (to come out of it later): each on a seen one at random
  int16_t *vis = M.iv;
  int nv = 0;
  for (int k = 0; k < M.hi; k++)
    if (M.p[k].tg >= 0) vis[nv++] = k;
  if (nv)
    for (int k = 0; k < M.hi; k++) {
      MoP &p = M.p[k];
      if (p.tg < 0 && !p.fl) p.host = vis[(int)(mo_hash(k * 977u + M.nonce) * nv) % nv];
    }
  ta[5] = micros();
  if (!local) for (int k = 2; k < 5; k++) M.ap[k] = ta[k + 1] - ta[k];
}

// ================= A frame =================
static void mo_rest(MoRun &M, MoP &p, float ta) {
  if (p.src >= 0) {
    MoL L;
    mo_live(M, mo_t(M, p.src), ta, L);
    p.x = L.x, p.y = L.y, p.r = L.r, p.a = L.a, p.z = L.z;
    return;
  }
  if (p.src == -2) return;  // (stays as it is)
  if (p.host >= 0) {
    const MoP &h = M.p[p.host];
    p.x = h.x, p.y = h.y, p.z = h.z;
  }
  p.a = 0, p.r = 0;
}
static void mo_step_dot(MoRun &M, int k, float ta) {
  MoP &p = M.p[k];
  if (!p.fl) return mo_rest(M, p, ta);
  MoF &f = M.f[k];
  if (p.fl == 1) {
    if (M.t < f.t0) return mo_rest(M, p, ta);
    p.fl = 2, f.ts = M.t;
    if (p.from >= 0) {
      const MoP &h = M.p[p.from];
      f.fx = h.x, f.fy = h.y, f.fr = h.r * 0.6f, f.fa = 0, f.fz = h.z;
    } else {
      mo_rest(M, p, ta);
      f.fx = p.x, f.fy = p.y, f.fr = p.r, f.fa = p.a, f.fz = p.z;
    }
    MoL L;
    if (p.to >= 0) mo_live(M, mo_t(M, p.to), ta, L);
    else L = {f.fx, f.fy, f.fr, 0, f.fz};
    f.a0 = mo_atan2(f.fy - f.vy, f.fx - f.vx), f.r0 = halo_sqrt((f.fx - f.vx) * (f.fx - f.vx) + (f.fy - f.vy) * (f.fy - f.vy));
    f.a1 = mo_atan2(L.y - f.ty, L.x - f.tx), f.r1 = halo_sqrt((L.x - f.tx) * (L.x - f.tx) + (L.y - f.ty) * (L.y - f.ty));
    f.lx = L.x, f.ly = L.y;
  }
  const float u = (M.t - f.ts) / f.dur;
  if (u >= 1) {
    p.fl = 0;
    if (p.leave) p.src = -1, p.host = p.to >= 0 && mo_t(M, p.to).pid >= 0 ? mo_t(M, p.to).pid : p.host;
    else p.src = p.to;
    return mo_rest(M, p, ta);
  }
  MoL L;
  if (p.to >= 0) mo_live(M, mo_t(M, p.to), ta, L, u > 0.85f);  // (its place's shiver only as it lands)
  else L = {f.lx, f.ly, f.fr, 0, f.fz};
  if (p.leave) L.a = 0, L.r *= 0.5f;
  const float e = mo_ease(u), s = mo_sin(HALO_PI * e);
  float x, y;
  if (p.mode == MO_BURST) {
    const float cx = mo_lerp(f.vx, f.tx, e), cy = mo_lerp(f.vy, f.ty, e);
    const float da = mo_wrap(f.a1 - f.a0);
    const float ang = f.a0 + da * e;
    float rad = mo_lerp(f.r0, f.r1, e);
    rad += f.bulge * 90 * s;
    x = cx + mo_cos(ang) * rad + (L.x - f.lx) * e, y = cy + mo_sin(ang) * rad + (L.y - f.ly) * e;
  } else if (p.mode == MO_WAVE) {
    x = mo_lerp(f.fx, L.x, e) - f.push * s, y = mo_lerp(f.fy, L.y, e) - f.lift * s;
  } else {
    const float dx = L.x - f.fx, dy = L.y - f.fy, d2 = dx * dx + dy * dy, d = d2 > 1e-4f ? halo_sqrt(d2) : 0.01f;
    const float c = f.curl * fminf(150, d * 0.7f) * s / d;
    x = f.fx + dx * e - dy * c, y = f.fy + dy * e + dx * c;
  }
  const float ea = p.leave ? mo_smooth(0.3f, 1, u) : f.fa < 0.02f ? mo_smooth(0, 0.5f, u) : e;
  p.x = x, p.y = y, p.z = mo_lerp(f.fz, L.z, e);
  p.r = mo_lerp(f.fr, L.r, e) * (p.mode == MO_BURST ? 1 + 0.15f * s : 1);
  p.a = fminf(1, mo_lerp(f.fa, L.a, ea) * (1 + 0.25f * s));
  // A big picture (a long text, the date): every other dot fades mid-way — ~700 dots flying over half the screen took
  // 17–18 ms a frame to draw on the board (59 Hz has 16.9); the faintest flying ones are not drawn (mo_layout)
  if (M.thin == 1 ? (k & 1) : M.thin == 2 ? k % 3 != 0 : false) p.a *= 1 - 0.9f * s;
}
static void mo_color(const MoRun &M, float x, uint8_t sem, float t, float o[3]) {
  uint32_t c = M.col;
  if (M.pal == 6 && sem) {
    c = sem == MS_CLOUD && M.wx == 3 ? 0xA8A2D2 : MO_SEM[sem];
  } else if (M.pal >= 1 && M.pal <= 4) {
    const float u = mo_c01((x - 30) * (1 / (MO_W - 60)));
    const uint32_t *s = MO_STOPS[M.pal];
    const int n = s[2] ? 3 : 2;
    const float f = u * (n - 1);
    const int i = f >= n - 1 ? n - 2 : (int)f;
    const float w = f - i;
    for (int k = 0; k < 3; k++) {
      const int sh = 16 - 8 * k;
      o[k] = mo_lerp((s[i] >> sh) & 255, (s[i + 1] >> sh) & 255, w);
    }
    return;
  } else if (M.pal == 5) {  // the rainbow: hue across, drifting (s 0.9, l 0.7)
    const float u = mo_c01((x - 30) * (1 / (MO_W - 60))), h = mo_mod(u * 280 + t * 30, 360) * (1 / 60.0f);
    const float C = 0.54f * 255, m = 0.43f * 255;
    const int i = (int)h;
    const float f = h - i, X = C * (i & 1 ? 1 - f : f);
    float r = 0, g = 0, b = 0;
    switch (i % 6) {
      case 0: r = C, g = X; break;
      case 1: r = X, g = C; break;
      case 2: g = C, b = X; break;
      case 3: g = X, b = C; break;
      case 4: r = X, b = C; break;
      default: r = C, b = X;
    }
    o[0] = r + m, o[1] = g + m, o[2] = b + m;
    return;
  } else if (M.pal == 7) {
    const float u = mo_c01((x - 30) * (1 / (MO_W - 60)));
    for (int k = 0; k < 3; k++) {
      const int sh = 16 - 8 * k;
      o[k] = mo_lerp((M.col >> sh) & 255, (M.col2 >> sh) & 255, u);
    }
    return;
  }
  o[0] = (c >> 16) & 255, o[1] = (c >> 8) & 255, o[2] = c & 255;
}

// ================= The layer =================
static void mo_layer_free(FaceRun &R) {
  MoRun *M = R.mo;
  if (!M) return;
  free(M->pic[0].t), free(M->pic[0].g), free(M->p), free(M->f), free(M->now), free(M->z), free(M->bx), free(M->b_first),
      free(M->b_ofs), free(M->kv);
  for (HaloMask &m : M->disc) free((void *)m.bits);
  free(M);
  R.mo = nullptr;
}
static void mo_layer_build(const FaceScreen &S, int i) {
  FaceRun &R = S.run[i];
  mo_init();
  MoRun *M = (MoRun *)heap_caps_calloc(1, sizeof(MoRun), MALLOC_CAP_SPIRAM);
  if (!M) return;
  M->pic[0].t = (MoT *)heap_caps_calloc(MO_TG * 2, sizeof(MoT), MALLOC_CAP_SPIRAM);
  M->pic[0].g = (MoG *)heap_caps_calloc(MO_GR * 2, sizeof(MoG), MALLOC_CAP_SPIRAM);
  M->p = (MoP *)heap_caps_calloc(MO_MAX, sizeof(MoP), MALLOC_CAP_SPIRAM);
  M->f = (MoF *)heap_caps_calloc(MO_MAX, sizeof(MoF), MALLOC_CAP_SPIRAM);
  M->now = (MoDot *)heap_caps_calloc(MO_MAX * 2, sizeof(MoDot), MALLOC_CAP_SPIRAM);
  M->z = (float *)heap_caps_calloc(MO_MAX * 2, sizeof(float), MALLOC_CAP_SPIRAM);  // (z, then the order)
  M->bx = (float *)heap_caps_calloc(MO_MAX * 2, sizeof(float), MALLOC_CAP_SPIRAM);
  M->b_first = (uint8_t *)heap_caps_calloc(MO_MAX * 2, 1, MALLOC_CAP_SPIRAM);
  M->b_ofs = (uint16_t *)heap_caps_calloc(MO_BK + 1 + MO_MAX * 4, sizeof(uint16_t), MALLOC_CAP_SPIRAM);
  M->kv = (float *)heap_caps_calloc(MO_MAX * 4 + MO_MAX * 2, sizeof(float), MALLOC_CAP_SPIRAM);
  if (!M->pic[0].t || !M->pic[0].g || !M->p || !M->f || !M->now || !M->z || !M->bx || !M->b_first || !M->b_ofs || !M->kv) {
    R.mo = M, mo_layer_free(R);
    return;
  }
  M->pic[1].t = M->pic[0].t + MO_TG, M->pic[1].g = M->pic[0].g + MO_GR;
  M->was = M->now + MO_MAX, M->ord = (uint16_t *)(M->z + MO_MAX), M->by = M->bx + MO_MAX, M->b_m = M->b_first + MO_MAX;
  M->b_idx = M->b_ofs + MO_BK + 1;
  M->kt = M->kv + MO_MAX, M->sx = M->kt + MO_MAX, M->sy = M->sx + MO_MAX;
  M->iv = (int16_t *)(M->sy + MO_MAX), M->it = M->iv + MO_MAX, M->used = (uint8_t *)(M->it + MO_MAX);
  for (int k = 0; k < MO_MAX; k++) {
    MoP &p = M->p[k];
    p.x = MO_CX, p.y = MO_CY, p.tg = p.src = p.to = p.from = -1, p.host = -1, p.cr = p.cg = p.cb = 255;
    M->ord[k] = k;
  }
  for (int k = 0; k < MO_DISCS; k++) mo_mask(M->disc[k], MO_DISC0 + k);
  M->box[0] = M->box[1] = 0, M->box[2] = M->box[3] = -1;
  M->want = M->shown = -1, M->sec = M->yday = -1, M->replay = -1, M->fmsg = -1;
  M->lseq = mo_cmd_seq, M->fresh = true, M->speed = 1;
  R.mo = M;
}

// The picture it shows — or is about to (built, its dots matched next frame)
static inline int mo_pic_now(const MoRun &M) { return M.pend ? M.pend_pic : M.shown; }
// The text, from the layer (layers.h, the page) or from Live (live.h "live T …": a copy of its own)
static void mo_set_text(MoRun &M, const char *s) {
  char t[MO_TXT];
  int n = 0;
  for (const char *c = s ? s : ""; *c && n < MO_TXT - 1; c++) t[n++] = *c == '\n' || *c == '\r' ? ' ' : *c;
  t[n] = 0;
  if (!strcmp(t, M.text)) return;
  memcpy(M.text, t, n + 1);
  M.text_at = M.t;
  if (!M.started || (M.say >= 1 && M.say <= 3)) return;  // (already on its way out of the orb: it shows this one)
  if (M.say == 4 || M.want == MO_TEXT || mo_pic_now(M) == MO_TEXT) M.say = mo_pic_now(M) == MO_ORB ? 2 : 1, M.say_at = M.t;  // (it speaks: out of the orb)
}
static void mo_show(MoRun &M, const FaceLayer &L, int pic, bool local = false, int dir = 0) {
  M.say = 0;
  mo_apply(M, L, pic, local, dir);
}
// ================= Dot watch face (MO_FACE): its pages, its lines, the finger =================
static void mo_face_show(MoRun &M, const FaceLayer &L, int dir) {
  mo_show(M, L, M.fmsg >= 0 ? MO_HOME : MO_FACE_PAGES[M.fpage & 3], false, dir);
}
static void mo_face_start(MoRun &M, const FaceLayer &L) {
  M.fpage = 0, M.fmsg = -1, M.fhold = false;
  mo_face_show(M, L, 1);
}
static void mo_face_go(MoRun &M, const FaceLayer &L, int delta) {  // a swipe: +1 — on (right to left), −1 — back
  M.fmsg = -1, M.fhold = false, M.fpage = (M.fpage + delta + 4) & 3;
  mo_face_show(M, L, delta);
}
static void mo_face_tap(MoRun &M, const FaceLayer &L) {
  if (M.fmsg >= 0) {  // a line: back into the orb at once
    M.fmsg = -1;
    return mo_face_show(M, L, 0);
  }
  const int pg = MO_FACE_PAGES[M.fpage & 3];
  if (pg == MO_WX) {  // the weather: the next one (a demo)
    M.wx = (M.wx + 1) & 3;
    return mo_show(M, L, MO_WX);
  }
  if (pg == MO_ORB) {  // the orb turns into the next line at once; back after a while
    M.fmsg = M.fnext, M.fnext = (M.fnext + 1) % 10, M.fmsg_at = M.t + 1.05f / M.speed + 3.4f;
    mo_face_show(M, L, 0);
  }
}
static const float MO_TOUR_HOLD[6] = {3.2f, 5, 3.6f, 3.4f, 3.2f, 4};
static const uint8_t MO_TOUR_PIC[6] = {MO_ORB, MO_CLOCK, MO_DATE, MO_WX, MO_WX, MO_TEXT}, MO_TOUR_WX[6] = {0, 0, 0, 0, 1, 0};
static void mo_tour_step(MoRun &M, const FaceLayer &L) {
  const int k = M.tour_i++ % 6;
  if (MO_TOUR_PIC[k] == MO_WX) M.wx = MO_TOUR_WX[k];
  mo_show(M, L, MO_TOUR_PIC[k]);
  M.tour_at = M.t + MO_TOUR_HOLD[k] + 1.05f / M.speed;
}
// The layer's numbers (and the command's) into what it shows: a picture — the dots fly to it; the rest — at once
static void mo_settings(MoRun &M, const FaceLayer &L) {
  const int p3 = (int)lroundf(L.p3), want = (int)lroundf(L.p2);
  int wx = p3 & 7, fly = (p3 >> 3) & 3, dens = (p3 >> 5) & 3, replay = (p3 >> 7) & 63, lang = (p3 >> 13) & 1;
  const int pal = (int)lroundf(L.p) & 7;
  if (pal != M.pal || L.color != M.col || L.color2 != M.col2) M.cstamp++;
  M.pal = pal, M.life = (L.spacing < 0 ? 0 : L.spacing > 100 ? 100 : L.spacing) / 100.0f;
  const int sp = (int)(L.color3 & 0xFFFF);
  M.speed = sp < 50 ? 1 : sp > 200 ? 2 : sp / 100.0f;
  M.col = L.color, M.col2 = L.color2;
  const char *lt = L.text ? L.text : "";
  if (strncmp(lt, M.ltext, MO_TXT - 1)) strlcpy(M.ltext, lt, MO_TXT), mo_set_text(M, lt);  // (the layer's text changed)
  wx = wx > 3 ? 0 : wx, dens = dens > 2 ? 1 : dens, fly = fly > MO_BURST ? MO_WAVE : fly;
  const int pic = want < 0 || want > MO_FACE ? MO_ORB : want;
  if (lang != M.lang) {
    M.lang = lang;
    if (M.started && mo_pic_now(M) == MO_HOME) mo_show(M, L, MO_HOME);
  }
  if (!M.started) {  // (the first frame: the picture blooms out of the middle)
    M.started = true, M.want = M.lwant = pic, M.wx = M.lwx = wx, M.fly = M.lfly = fly, M.dens = dens, M.replay = replay;
    if (pic == MO_TOUR) M.tour_i = 0, mo_tour_step(M, L);
    else if (pic == MO_FACE) mo_face_start(M, L);
    else mo_show(M, L, pic);
    return;
  }
  if (fly != M.lfly) M.fly = M.lfly = fly;
  if (dens != M.dens) M.dens = dens, mo_show(M, L, mo_pic_now(M));
  if (pic != M.lwant) {
    M.want = M.lwant = pic, M.wx = M.lwx = wx;
    if (pic == MO_TOUR) M.tour_i = 1, mo_tour_step(M, L);
    else if (pic == MO_FACE) mo_face_start(M, L);
    // a text: out of the orb if the text came just now (Send); else in a moment — the text may be on its way (Live
    // sends it on a line of its own)
    else if (pic == MO_TEXT) M.say = M.t - M.text_at < 0.5f ? (mo_pic_now(M) == MO_ORB ? 2 : 1) : 4, M.say_at = M.t + (M.say == 4 ? 0.15f : 0);
    else mo_show(M, L, pic);
  } else if (wx != M.lwx) {
    M.wx = M.lwx = wx;
    if (mo_pic_now(M) == MO_WX && M.want != MO_TOUR) mo_show(M, L, MO_WX);
  }
  if (replay != M.replay) {
    M.replay = replay, M.nonce++;
    mo_show(M, L, mo_pic_now(M));
  }
}
static void mo_commands(MoRun &M, const FaceLayer &L) {
  if (M.lseq == mo_cmd_seq) return;
  M.lseq = mo_cmd_seq;
  if (mo_cmd_fly >= 0) M.fly = mo_cmd_fly;
  if (mo_cmd_say) {
    mo_set_text(M, mo_cmd_text);
    if (M.want != MO_TEXT) M.want = MO_TEXT, M.say = mo_pic_now(M) == MO_ORB ? 2 : 1, M.say_at = M.t;
    return;
  }
  if (mo_cmd_wx >= 0) M.wx = mo_cmd_wx;
  if (mo_cmd_face && M.want == MO_FACE) {  // morph left | right | tap | hold | release — the finger, without one
    const int c = mo_cmd_face;
    mo_cmd_face = 0;
    if (c == 1 || c == -1) mo_face_go(M, L, c);
    else if (c == 2) mo_face_tap(M, L);
    else M.fhold = c == 3 && MO_FACE_PAGES[M.fpage & 3] == MO_ORB && M.fmsg < 0;
    return;
  }
  if (mo_cmd_pic == 100) M.want = (mo_pic_now(M) + 1) % MO_TOUR, mo_show(M, L, M.want);
  else if (mo_cmd_pic == MO_TOUR) M.want = MO_TOUR, M.tour_i = 1, mo_tour_step(M, L);
  else if (mo_cmd_pic == MO_FACE) M.want = MO_FACE, mo_face_start(M, L);
  else if (mo_cmd_pic >= 0) M.want = mo_cmd_pic, mo_show(M, L, mo_cmd_pic);
}

static inline float mo_vx(const MoRun &M, float x) { return halo_view_x(M.v, x); }
static inline float mo_vy(const MoRun &M, float y) { return halo_view_y(M.v, y); }
static void mo_damage(const MoRun &M, float x0, float y0, float x1, float y1) {
  halo_damage_f(mo_vx(M, x0), mo_vy(M, y0), mo_vx(M, x1), mo_vy(M, y1));
}

static void mo_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  MoRun *Mp = R.mo;
  if (!Mp) return;
  MoRun &M = *Mp;
  const uint32_t now = halo_ms();
  float dt = M.ms ? (now - M.ms) / 1000.0f : 0;
  dt = dt < 0 ? 0 : dt > 0.05f ? 0.05f : dt;
  M.ms = now;
  M.v = v, M.v.a *= a;
  if (M.v.a <= 0 && M.box[2] < M.box[0] && M.started) {  // (hidden, and nothing of it on screen)
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
    M.vh = 0;
    return;
  }
  if (!fc_calm) M.t += dt;
  else  // (Always On: time stands still — a flight would freeze half-way; its dots land at once)
    for (int k = 0; k < M.hi; k++) {
      MoP &p = M.p[k];
      if (!p.fl) continue;
      p.fl = 0;
      if (p.leave) p.src = -1, p.a = 0, p.host = p.to >= 0 && mo_t(M, p.to).pid >= 0 ? mo_t(M, p.to).pid : p.host;
      else p.src = p.to >= 0 ? p.to : -2;
    }
  if (M.t > 3600) {  // (rebased now and then: a float's seconds lose their fractions over hours)
    bool busy = M.say;
    for (int k = 0; k < MO_MAX && !busy; k++) busy = M.p[k].fl;
    if (!busy) M.tb = mo_mod(M.tb + M.t, 1200), M.tour_at -= M.t, M.text_at -= M.t, M.fmsg_at -= M.t, M.t = 0;
  }
  const float ta = mo_mod(M.t + M.tb, 1200);
  M.lis += ((M.fhold ? 1 : 0) - M.lis) * (1 - expf(-dt * (M.fhold ? 7 : 3)));
  if (M.lis < 0.002f) M.lis = 0;
  {  // a made-up voice for the listening orb (agent.h ag_voice): syllables in phrases, 0..1
    const float ph = mo_c01(0.4f + 1.6f * mo_sin(ta * 0.85f + 0.7f * mo_sin(ta * 0.33f)));
    M.voice = ph * (0.25f + 0.75f * halo_sqrt(fabsf(mo_sin(ta * 6.1f))) * (0.55f + 0.45f * mo_sin(ta * 2.3f + 1)));
  }
  M.yaw = mo_mod(M.yaw + dt * (0.35f + 1.6f * M.e + 1.4f * M.lis), 2 * HALO_PI), M.e *= expf(-dt * 1.1f);
  M.cyw = mo_cos(M.yaw), M.syw = mo_sin(M.yaw);
  struct tm tm;
  const bool clock = mo_now(tm);
  M.blink = 0.35f + 0.65f * (0.5f + 0.5f * mo_cos(2 * HALO_PI * ((halo_ms() % 1000) / 1000.0f)));
  {
    const float sp = mo_mod(ta, 4) * 0.25f;
    M.sweep = sp < 0.62f ? -80 + sp * (1 / 0.62f) * (MO_W + 160) : -999;
  }
  // The frame onto the screen: the page's 502 × 410 at its size (a round screen: inside its circle)
#ifdef HALO_ROUND
  M.sc = L.k * (HALO_W / 560.0f);
#else
  M.sc = L.k * fminf(HALO_W / 502.0f, HALO_H / 410.0f);
#endif
  M.cx = CX + L.dx, M.cy = CY + L.dy;
  R.ax = M.cx, R.ay = M.cy;
  uint32_t tq[7];
  tq[0] = micros();
  mo_settings(M, L);
  mo_commands(M, L);
  // what it does by itself: the tour, the text out of the orb, the clock's seconds
  if (M.want == MO_TOUR && M.t >= M.tour_at) mo_tour_step(M, L);
  if (M.say == 1) mo_show(M, L, MO_ORB), M.say = 2, M.say_at = M.t + 1.05f / M.speed + 0.45f;
  else if (M.say == 2 && M.t >= M.say_at) M.e = 1, M.say = 3, M.say_at = M.t + 0.52f;
  else if ((M.say == 3 || M.say == 4) && M.t >= M.say_at) mo_show(M, L, MO_TEXT);
  // (not while a picture waits for its dots: the second's turn put it off for good — one swipe in thirty did nothing)
  const int sec = tm.tm_min * 60 + tm.tm_sec;  // (asleep in Always On it wakes at second 0 each time)
  if (clock && !M.pend && M.shown == MO_CLOCK && sec != M.sec) mo_show(M, L, MO_CLOCK, true);
  if (clock && !M.pend && M.shown == MO_DATE && tm.tm_yday != M.yday && M.yday >= 0) mo_show(M, L, MO_DATE);
  if (clock) M.sec = sec, M.yday = tm.tm_yday;
  if (M.want == MO_FACE && M.fmsg >= 0 && M.t >= M.fmsg_at) M.fmsg = -1, mo_face_show(M, L, 0);  // (the line: back)
  if (M.pend == 2 && (fc_calm || !M.pend_new)) {
    mo_apply_match(M);
    if (fc_calm)  // (Always On: one frame a minute — every dot on its new place in this one; it took three: an old time)
      for (int k = 0; k < M.hi; k++) {
        MoP &p = M.p[k];
        if (!p.fl) continue;
        p.fl = 0;
        if (p.leave) p.src = -1, p.a = 0, p.host = p.to >= 0 && mo_t(M, p.to).pid >= 0 ? mo_t(M, p.to).pid : p.host;
        else p.src = p.to >= 0 ? p.to : -2;
      }
  }
  M.pend_new = false;

  // The dots this frame (a hidden one at rest is left as it is: unseen, and nothing reads where it is)
  tq[1] = micros();
  for (int k = 0; k < M.hi; k++)
    if (M.p[k].tg >= 0 || M.p[k].fl) mo_step_dot(M, k, ta);
  tq[2] = micros();
  const float kc = 1 - expf(-dt * 6), sc = M.sc;
  int nv = 0, nf = 0;
  bool deep = false;  // (an orb's dot seen: back to front matters)
  float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
  for (int k = 0; k < M.hi; k++) {
    MoP &p = M.p[k];
    MoDot d = {0, 0, 0, 0, 0};
    if ((p.tg >= 0 || p.fl) && p.a > (p.fl == 2 ? 0.12f : 0.5f / 15) && p.r > 0.25f) {
      M.z[k] = p.z, deep |= p.z < 0.999f;
      if (p.fl || p.cs != M.cstamp || M.pal == 5) {  // (a dot at rest whose color has settled keeps it: no palette work)
        float c[3];
        mo_color(M, p.x, p.sem, ta, c);
        const float dr = c[0] - p.cr, dg = c[1] - p.cg, db = c[2] - p.cb;
        p.cr += dr * kc, p.cg += dg * kc, p.cb += db * kc;
        if (!p.fl && fabsf(dr) + fabsf(dg) + fabsf(db) < 1.5f) p.cr = c[0], p.cg = c[1], p.cb = c[2], p.cs = M.cstamp;
      }
      const float X = M.cx + (p.x - MO_CX) * sc, Y = M.cy + (p.y - MO_CY) * sc, rr = p.r * sc;
      int m = mo_round(2 * rr) - MO_DISC0;
      m = m < 0 ? 0 : m >= MO_DISCS ? MO_DISCS - 1 : m;
      const uint32_t rgb = (uint32_t)p.cr << 16 | (uint32_t)p.cg << 8 | (uint32_t)p.cb;
      d = {(int16_t)mo_round(X * 2), (int16_t)mo_round(Y * 2), (uint8_t)m, (uint8_t)mo_round(mo_c01(p.a) * 15),
           (uint16_t)(((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F))};
      if (d.a) {
        nv++, nf += p.fl == 2;
        const float h = (MO_DISC0 + m) / 2.0f + 1;
        bx0 = fminf(bx0, X - h), by0 = fminf(by0, Y - h), bx1 = fmaxf(bx1, X + h), by1 = fmaxf(by1, Y + h);
      }
    }
    M.now[k] = d;
  }
  M.n_vis = nv, M.n_fly = nf;
  tq[3] = micros();
  // A new view, place or size: all of it again — where it was and where it is
  uint32_t vh = 2166136261u;
  for (const float f : {M.v.x, M.v.y, M.v.s, M.v.a, M.cx, M.cy, M.sc}) vh = (vh ^ fc_fbits(f)) * 16777619u;
  const bool whole = vh != M.vh;
  M.vh = vh;
  if (nv) {
    const float box[4] = {mo_vx(M, bx0), mo_vy(M, by0), mo_vx(M, bx1), mo_vy(M, by1)};
    memcpy(R.box, box, sizeof box);
  } else {
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  }
  if (M.v.a <= 0) R.box[2] = R.box[0] - 1;
  if (whole) {
    if (M.box[2] >= M.box[0]) halo_damage_f(M.box[0], M.box[1], M.box[2], M.box[3]);
    if (R.box[2] >= R.box[0]) halo_damage_f(R.box[0], R.box[1], R.box[2], R.box[3]);
  } else {
    // What changed: its old place and its new one. Many at once (a flight, a shivering text: they change all over) —
    // one box round them (a call a dot cost ~2 ms a frame on the board)
    int nc = 0;
    float u0 = 1e9f, v0 = 1e9f, u1 = -1e9f, v1 = -1e9f;
    for (int pass = 0; pass < 2; pass++) {
      for (int k = 0; k < M.hi; k++) {
        const MoDot &d = M.now[k], &w = M.was[k];
        if (!memcmp(&d, &w, sizeof d)) continue;
        for (const MoDot *q : {&w, &d}) {
          if (!q->a) continue;
          const float r = (MO_DISC0 + q->m) / 2.0f + 1, x = q->x2 * 0.5f, y = q->y2 * 0.5f;
          if (pass) mo_damage(M, x - r, y - r, x + r, y + r);
          else nc++, u0 = fminf(u0, x - r), v0 = fminf(v0, y - r), u1 = fmaxf(u1, x + r), v1 = fmaxf(v1, y + r);
        }
      }
      if (nc > 96) {
        mo_damage(M, u0, v0, u1, v1);
        break;
      }
      if (!nc) break;
    }
  }
  memcpy(M.box, R.box, sizeof R.box);
  memcpy(M.was, M.now, M.hi * sizeof(MoDot));
  tq[4] = micros();
  // Back to front (the orb's far side under its near one): the order of the last frame put right — nearly sorted. Only
  // with an orb's dots in it: the rest lie flat, side by side
  uint16_t *o = M.ord;
  for (int k = 1; deep && k < MO_MAX; k++) {
    const uint16_t q = o[k];
    const float zq = M.z[q];
    int j = k - 1;
    while (j >= 0 && M.z[o[j]] > zq) o[j + 1] = o[j], j--;
    o[j + 1] = q;
  }
  tq[5] = micros();
  // Into the bands, back to front: a band draws only its own dots (by rows; held wide — by columns). In a move (a
  // transition of the screen) the dimmest are left out
  const float s = M.v.s;
  const bool rest = s == 1 && M.v.a >= 0.999f;
  uint16_t pos[MO_BK + 1];
  memset(pos, 0, sizeof pos);
  for (int pass = 0; pass < 2; pass++) {
    if (pass) {
      int sum = 0;
      for (int b = 0; b < MO_BK; b++) M.b_ofs[b] = sum, sum += pos[b], pos[b] = M.b_ofs[b];
      M.b_ofs[MO_BK] = sum;
    }
    for (int k = 0; k < MO_MAX; k++) {
      const int j = M.ord[k];
      if (j >= M.hi) continue;
      const MoDot &d = M.now[j];
      if (!pass) M.b_first[j] = 255;
      if (!d.a || (!rest && d.a <= 3) || M.v.a <= 0) continue;
      int mi = d.m;
      if (s != 1) mi = mo_round((MO_DISC0 + d.m) * s) - MO_DISC0, mi = mi < 0 ? 0 : mi >= MO_DISCS ? MO_DISCS - 1 : mi;
      const float hw = M.disc[mi].w / 2.0f, px = mo_vx(M, d.x2 * 0.5f), py = mo_vy(M, d.y2 * 0.5f);
#ifdef HALO_TALL_BANDS
      const float lo = px - hw, hi = px + hw, lim = HALO_W;
#else
      const float lo = py - hw, hi = py + hw, lim = HALO_H;
#endif
      if (hi < 0 || lo >= lim) continue;
      const int b0 = lo < 0 ? 0 : (int)(lo * (1.0f / MO_BW));
      const int b1 = (int)(hi * (1.0f / MO_BW)) >= MO_BK ? MO_BK - 1 : (int)(hi * (1.0f / MO_BW));
      if (!pass) {
        M.bx[j] = px - hw, M.by[j] = py - hw, M.b_first[j] = b0, M.b_m[j] = mi;
        for (int b = b0; b <= b1; b++) pos[b]++;
      } else
        for (int b = b0; b <= b1; b++) M.b_idx[pos[b]++] = j;
    }
  }
  tq[6] = micros();
  // (morph stat: the update's parts, the mean and the worst since the last stat)
  const uint32_t part[7] = {tq[1] - tq[0], tq[2] - tq[1], tq[3] - tq[2], tq[4] - tq[3], tq[5] - tq[4], tq[6] - tq[5], tq[6] - tq[0]};
  for (int k = 0; k < 7; k++) M.us[k] += part[k], M.us_max[k] = part[k] > M.us_max[k] ? part[k] : M.us_max[k];
  M.us_n++;
  if (mo_cmd_stat) {
    mo_cmd_stat = false;
    const uint32_t n = M.us_n ? M.us_n : 1;
    Serial.printf("morph: last picture µs: refs %lu, build %lu, keep %lu, match %lu, hide %lu\n", (unsigned long)M.ap[0],
                  (unsigned long)M.ap[1], (unsigned long)M.ap[2], (unsigned long)M.ap[3], (unsigned long)M.ap[4]);
    Serial.printf("morph: internal heap %u free, %u in one piece\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    Serial.printf("morph: %s, %d dots, %d flying, %d places; update µs mean/max: settings %lu/%lu dots %lu/%lu looks %lu/%lu "
                  "damage %lu/%lu order %lu/%lu bands %lu/%lu all %lu/%lu (%lu frames)\n",
                  MO_PIC_NAMES[M.shown < 0 ? 0 : M.shown], nv, nf, M.pic[M.cur].nt, (unsigned long)(M.us[0] / n),
                  (unsigned long)M.us_max[0], (unsigned long)(M.us[1] / n), (unsigned long)M.us_max[1],
                  (unsigned long)(M.us[2] / n), (unsigned long)M.us_max[2], (unsigned long)(M.us[3] / n),
                  (unsigned long)M.us_max[3], (unsigned long)(M.us[4] / n), (unsigned long)M.us_max[4],
                  (unsigned long)(M.us[5] / n), (unsigned long)M.us_max[5], (unsigned long)(M.us[6] / n),
                  (unsigned long)M.us_max[6], (unsigned long)M.us_n);
    memset(M.us, 0, sizeof M.us), memset(M.us_max, 0, sizeof M.us_max), M.us_n = 0;
  }
}

static void mo_draw(const FaceScreen &S, int i) {
  const MoRun *M = S.run[i].mo;
  if (!M || M->v.a <= 0) return;
  const float va = M->v.a;
#ifdef HALO_TALL_BANDS
  const int r0 = hb.x0 < 0 ? 0 : hb.x0 / MO_BW, r1 = hb.x1 / MO_BW;
#else
  const int r0 = hb.y < 0 ? 0 : hb.y / MO_BW, r1 = (hb.y + hb.rows - 1) / MO_BW;
#endif
  for (int b = r0; b <= r1 && b < MO_BK; b++)
    for (int e = M->b_ofs[b]; e < M->b_ofs[b + 1]; e++) {
      const int j = M->b_idx[e];
      if (b != (M->b_first[j] > r0 ? M->b_first[j] : r0)) continue;  // (a dot in several of this band's: once)
      const MoDot &d = M->now[j];
      const HaloMask &m = M->disc[M->b_m[j]];
      const float x = M->bx[j], y = M->by[j];
      if (!m.bits || !halo_hits(x, y, x + m.w, y + m.w)) continue;
      const uint32_t rgb = (uint32_t)(d.c >> 11) * 255 / 31 << 16 | (uint32_t)((d.c >> 5) & 63) * 255 / 63 << 8 | (uint32_t)(d.c & 31) * 255 / 31;
      halo_mask(m, x, y, rgb, d.a / 15.0f * va);
    }
}

// The finger on a Dot watch face of the face screen, while the face is shown and still: a swipe sideways — its pages
// (taken before Halo's navigation sees it: a project whose gallery opens sideways keeps the face's swipes on the face);
// a tap — the weather's next, the orb's line, a line back; held 250 ms on the orb — it listens until let go
static void mo_face_input(const FaceScreen &S) {
  HaloFinger &f = halo_finger;
  for (int i = S.n - 1; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    MoRun *M = S.run[i].mo;
    if (L.kind != FL_MORPH || L.hidden || !M || !M->started || M->want != MO_FACE) continue;
    const bool here = halo_nav_on_face() && !halo_nav_over() && !fc_calm;
    if (!here) {
      M->fhold = M->fswipe = false;
      return;
    }
    if (f.drag_start && f.horiz && halo_finger_claim(M)) M->fswipe = true, M->fhold = false;
    if (M->fswipe && f.released) {
      M->fswipe = false;
      const float dx = f.x - f.x0;
      if (fabsf(dx) > 40 || fabsf(f.vx) > 400) mo_face_go(*M, L, dx < 0 ? 1 : -1);
    }
    if (f.down && !f.dragging && !f.owner && !M->fhold && MO_FACE_PAGES[M->fpage & 3] == MO_ORB && M->fmsg < 0 &&
        halo_ms() - f.t0 > 250)
      M->fhold = M->fheld = true;
    if (M->fhold && (!f.down || f.dragging)) M->fhold = false;
    if (f.tap && !f.owner && !M->fheld) mo_face_tap(*M, L);
    if (!f.down) M->fheld = false;
    return;
  }
}
// A tap on a Dot morph of this screen (the top one under the finger, without a link): the next picture
static bool mo_tap(const FaceScreen &S) {
  const HaloFinger &f = halo_finger;
  if (!f.tap || f.owner) return false;
  for (int i = S.n - 1; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    MoRun *M = S.run[i].mo;
    if (L.kind != FL_MORPH || L.hidden || L.tap > 0 || !M || !M->started || M->want == MO_FACE) continue;
    if (f.x < M->box[0] || f.x > M->box[2] || f.y < M->box[1] || f.y > M->box[3]) continue;
    M->want = (mo_pic_now(*M) + 1) % MO_TOUR;
    mo_show(*M, L, M->want);
    return true;
  }
  return false;
}
// morph orb|clock|date|weather|text|tour|face|next · rain|sun|snow|storm · wave|swarm|burst · say <text> · stat ·
// left|right|tap|hold|release (Dot watch face without a finger)
static void mo_command(const char *a) {
  while (*a == ' ') a++;
  mo_cmd_pic = mo_cmd_fly = mo_cmd_wx = -1, mo_cmd_say = false;
  if (!strncmp(a, "say ", 4)) {
    strlcpy(mo_cmd_text, a + 4, sizeof mo_cmd_text), mo_cmd_say = true;
  } else if (!strcmp(a, "stat")) {
    mo_cmd_stat = true;
    return;
  } else if (!strcmp(a, "next")) {
    mo_cmd_pic = 100;
  } else if (!strcmp(a, "left") || !strcmp(a, "right") || !strcmp(a, "tap") || !strcmp(a, "hold") || !strcmp(a, "release")) {
    mo_cmd_face = *a == 'l' ? 1 : *a == 'r' && a[1] == 'i' ? -1 : *a == 't' ? 2 : *a == 'h' ? 3 : 4;
  } else {
    for (int k = 0; k <= MO_FACE; k++)
      if (!strcmp(a, MO_PIC_NAMES[k])) mo_cmd_pic = k;
    for (int k = 0; k < 4; k++) {
      if (k < 3 && !strcmp(a, MO_FLY_NAMES[k])) mo_cmd_fly = k;
      if (!strcmp(a, MO_WX_NAMES[k])) mo_cmd_wx = k, mo_cmd_pic = MO_WX;
    }
  }
  mo_cmd_seq++;
}
