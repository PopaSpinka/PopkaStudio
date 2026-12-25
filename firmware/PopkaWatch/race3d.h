// race3d.h — 3D Race, a game of the Games gallery: the 2.06 held wide, the hand is the wheel. The race and the renderer are
// lib/Soft3D's (scenes/race.h, soft3d.h), the same as the whole screen development/race3d; here — its life inside the watch:
//
//   picture   256 x 208, doubled on its way out (4 + 6 columns and 2 + 4 rows of the edges are cut), three frames in PSRAM;
//   cores     two tasks below Halo's own, made when the screen opens and gone with it: they draw the next frame while Halo
//             sends the last one. Every second pass of the panel, 30 a second, evenly: a frame is 20-29 ms of the 34. What costs is
//             the bus of the flash and PSRAM (16 KB of instruction cache for both cores), not the arithmetic: so FAR 28, O2;
//   wheel     the way the hand leans, from the accelerometer (halo_imu_*): "straight" is how it was held at the end of the
//             countdown. A finger on the glass brakes; back — as everywhere;
//   memory    the watch's internal memory is the phone visits' (rule 16, docs/popkawatch-core.md). The game takes it only
//             while its screen is open, and only what a visit does not need: r3_hot() leaves wxb_need_kb free (the
//             beacon's piece counted, as wxb_start counts it) — short of it the piece goes to PSRAM and the game is slower,
//             the visit is not. No code in IRAM. What is in PSRAM is made at the first opening and stays;
//   sleep     the hand moves — the watch is busy; lying still R3_STILL_S — idle as on any screen. The screen fading, for
//             Always On or for good — the sensor is back to waking the watch at once, the tasks go.
// The studio's page: one core, no sensor — it drives itself, a finger pulled sideways is the wheel.
// Commands: race — the numbers since the last asking; race auto — drives itself (trials; again — off).
// Included from settings.h.

#if defined(HALO_WATCH_WIDE) && HALO_W == 502 && (defined(__EMSCRIPTEN__) || (defined(FN_RACE) && FN_RACE))
#define HAS_RACE 1
#else
#define HAS_RACE 0
#endif

#if HAS_RACE
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <initializer_list>
#ifndef __EMSCRIPTEN__
#include <esp_heap_caps.h>
#include <esp_timer.h>
#endif
static bool race_off;  // power.h: the screen is on its way off, or off
static void *r3_cold(size_t n);
static void *r3_hot(size_t n);

// Soft3D's short names stay its own: a namespace, the macros given back after it
#pragma push_macro("TW")
#pragma push_macro("TH")
#pragma push_macro("PX")
#pragma push_macro("STEP")
#pragma push_macro("ROAD")
#pragma push_macro("KERB")
#pragma push_macro("RAIL")
#pragma push_macro("FAR")
#pragma push_macro("CARS")
#pragma push_macro("BAND")
#pragma push_macro("SPAN")
#undef TW
#undef TH
#undef PX
#undef STEP
#undef ROAD
#undef KERB
#undef RAIL
#undef FAR
#undef CARS
#undef BAND
#undef SPAN
#define TW 256
#define TH 208
#define BAND 8  // (not 16 as the screen of its own: the bands are the internal memory it takes — 16 KB, not 32)
#define FOCAL 145.0f
#define HUD_IN 14
#define ZNEAR 0.5f
#define ZSCALE 32500.0f
#define MAX_T 800  // (a lap's most is ~560)
#define TV_FAST
#define TV_ALLOC(n) r3_cold(n)
#define TV_ALLOC_FAST(n) r3_cold(n)
#define TV_COLD(T, name, n) static T *name
#define TV_COLD2(T, name, n, m) static T(*name)[m]
#pragma GCC push_options
#pragma GCC optimize("O2", "fast-math")  // (O3 unrolls it past the 16 KB of the instruction cache, both cores' and Halo's: 1 ms a frame)
#define FAR 28  // (pieces of the road ahead: 164 m, not 236 — a quarter of the frame's work, a little more haze)
namespace soft3d {
#include <soft3d.h>
#include <scenes/race.h>
}
#pragma GCC pop_options
enum { R3_W = TW, R3_H = TH, R3_BAND = BAND, R3_MAP = MAX_N };
static void r3_tables() {
  using namespace soft3d;
  sky_row = (uint16_t *)r3_cold(2 * TH * 2), ridge = (uint8_t(*)[512])r3_cold(2 * 512), map_xy = (uint8_t(*)[2])r3_cold(MAX_N * 2);
}
#undef TW
#undef TH
#undef PX
#undef STEP
#undef ROAD
#undef KERB
#undef RAIL
#undef FAR
#undef CARS
#undef BAND
#undef SPAN
#pragma pop_macro("TW")
#pragma pop_macro("TH")
#pragma pop_macro("PX")
#pragma pop_macro("STEP")
#pragma pop_macro("ROAD")
#pragma pop_macro("KERB")
#pragma pop_macro("RAIL")
#pragma pop_macro("FAR")
#pragma pop_macro("CARS")
#pragma pop_macro("BAND")
#pragma pop_macro("SPAN")

#define R3_CROP_X 4        // even: a pair of glass pixels stays one of the picture
#define R3_CROP_Y 2
#define R3_DEAD 2.0f       // degrees either side of straight that are still straight
#define R3_FULL 40.0f      // the wheel turned all the way (the user's hand, 25 Dec 2026: 28 was too sharp, 40 just right)
#define R3_COUNT_S 3.0f    // to the start: time to take the watch as a wheel
#define R3_STILL_S 60      // lying still this long — the watch may go to Always On
// A row of a frame, pixels: a little more than the picture. Rows 512 bytes apart fall into the same 8 sets of the data cache
// (32 KB, 8 ways): read by tall bands, each band took all its rows from PSRAM anew
#define R3_STRIDE (R3_W + 16)
#define R3_PIXELS (R3_STRIDE * R3_H)

static uint16_t *r3_fb[3];                   // pixels in the panel's own byte order
static volatile int r3_shown = -1, r3_ready = -1;
static bool r3_made;                         // the tables, the textures and the road are there
static HaloView r3_view;                     // the screen's, as laid out
static uint32_t r3_seen;                     // when it was last laid out (halo_ms; 0 — never)
static volatile bool r3_rest;                // the screen stands: the race goes
static volatile bool r3_finger;
static float r3_count = R3_COUNT_S;
static volatile float r3_tilt;               // -1 (left) .. 1 (right)
static volatile bool r3_live, r3_ask;        // the sensor speaks; "this is straight"
static bool r3_auto;
static float r3_best;                        // the best lap since the watch was started

static void r3_begin(float dt) {
  using namespace soft3d;
#ifdef __EMSCRIPTEN__
  const HaloFinger &f = halo_finger;  // (nobody holds the page: it drives itself till a finger takes the wheel)
  autopilot = !(r3_finger && r3_rest);
  r3_count = 0;
  if (!autopilot) {
    const float x = fmaxf(-1, fminf(1, (f.x - f.x0) / 70.0f)), y = (f.y0 - f.y) / 70.0f;
    in_x = x * (0.35f + 0.65f * fabsf(x)), in_y = y < -0.5f ? -1 : 0;
  }
#else
  autopilot = r3_auto;
  if (r3_count > 0 && !autopilot) {
    r3_count -= dt, in_x = in_y = 0;
    if (r3_count <= 0) r3_ask = true;
    return race_begin(0);  // (the picture stands)
  }
  if (!autopilot) {
    const float x = r3_live ? (float)r3_tilt : 0;
    in_x = x * (0.35f + 0.65f * fabsf(x)), in_y = r3_finger ? -1 : 0;  // (finer near the middle)
  }
#endif
  race_begin(dt);
  if (best_lap > 0) r3_best = best_lap;
}

// Into a band, over the scene: the race's own numbers, the countdown, the wheel — a line and how far the hand has leant
static void r3_overlay(uint16_t *col, int y0) {
  using namespace soft3d;
  race_overlay(col, y0);
  const uint16_t white = 0xFFDC;
  if (r3_count > 0 && !autopilot) {
    const char s[2] = {(char)('1' + (int)fmin2(r3_count, 2.9f)), 0};
    text(col, y0, R3_W / 2 - 15, 60, s, white, 6);
    text(col, y0, R3_W / 2 - 39, 112, "HOLD STRAIGHT", white);
  }
  const int cy = R3_H - 14, cx = R3_W / 2, at = cx + (int)(in_x * 34);
  for (int y = cy - 4; y <= cy + 4; y++) {
    if (y < y0 || y >= y0 + R3_BAND) continue;
    uint16_t *row = col + (y - y0) * R3_W;
    if (abs(y - cy) <= 1) for (int x = cx - 38; x <= cx + 38; x++) row[x] = (row[x] & 0xF7DE) >> 1;
    row[cx] = white;
    if (abs(y - cy) <= 3) for (int x = at - 3; x <= at + 3; x++) row[x] = in_y < -0.35f ? to565(255, 70, 50) : to565(255, 206, 70);
  }
}
static void r3_band(int y0, uint16_t *col, uint16_t *zb, uint16_t *to, int core) {
  soft3d::band(y0, col, zb, core);
  r3_overlay(col, y0);
  for (int r = 0; r < R3_BAND; r++) {
    const uint32_t *s = (const uint32_t *)(col + r * R3_W);
    uint32_t *d = (uint32_t *)(to + (y0 + r) * R3_STRIDE);
    for (int i = 0; i < R3_W / 2; i++) {
      const uint32_t p = s[i];
#ifdef __EMSCRIPTEN__
      d[i] = (uint32_t)HALO_PX((uint16_t)(p >> 16)) << 16 | HALO_PX((uint16_t)p);
#else
      d[i] = (p >> 8 & 0x00FF00FF) | (p & 0x00FF00FF) << 8;
#endif
    }
  }
}
static bool r3_short;  // no PSRAM for it: the screen stays black
static void r3_make() {  // at the first opening; it stays
  if (r3_made) return;
  r3_tables();
  for (auto &f : r3_fb) f = (uint16_t *)r3_cold(R3_PIXELS * 2);
  if (r3_short) return;
  soft3d::soft3d_init();
  if (r3_short) return;
  soft3d::race_init();
  r3_made = !r3_short;
}
static void r3_again() {  // a new race
  soft3d::race_reset();
  soft3d::best_lap = r3_best, r3_count = R3_COUNT_S;
}

#ifdef __EMSCRIPTEN__
static void *r3_cold(size_t n) { return calloc(1, n); }
static void r3_frame(float dt) {
  alignas(4) static uint16_t col[R3_W * R3_BAND], zb[R3_W * R3_BAND];
  r3_begin(dt);
  soft3d::race_quads(), soft3d::race_last(), soft3d::frame_sort();
  for (int y0 = 0; y0 < R3_H; y0 += R3_BAND) r3_band(y0, col, zb, r3_fb[0], 0);
  r3_shown = 0, halo_damage_all();
}
static bool race_busy() { return r3_seen && halo_ms() - r3_seen < 300 && !race_off; }
static void race_tick(float dt) {
  if (!r3_seen || halo_ms() - r3_seen >= 300) return;
  r3_make();
  r3_finger = halo_finger.down;
  static float over;
  over += dt;
  if (r3_shown >= 0 && over < 0.03f) return;  // (30 a second, as on the watch)
  r3_frame(fminf(over, 0.1f)), over = 0;
}
#else

// ---------- Memory ----------
static void *r3_cold(size_t n) {
  void *p = heap_caps_aligned_calloc(32, 1, n, MALLOC_CAP_SPIRAM);
  if (!p) r3_short = true, LOG("race: no PSRAM for %u bytes\n", (unsigned)n);
  return p;
}
#if FN_WXBLE
static int r3_visit_need();  // (wxble.h comes later: power.h)
#endif
static uint32_t r3_slow;  // bytes that had no internal memory left
static void *r3_hot(size_t n) {
  const unsigned fr = heap_caps_get_free_size(MALLOC_CAP_INTERNAL), big = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
#if FN_WXBLE
  const int need = r3_visit_need();
#else
  const int need = 24 * 1024;
#endif
  void *p = (int)(fr - n) >= need && big >= n + 2048 ? heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) : nullptr;
  if (!p) r3_slow += n, p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return p;
}

// ---------- The two tasks ----------
enum : uint8_t { R3_IDLE, R3_RUN, R3_QUIT };
static volatile uint8_t r3_state;
static uint16_t *r3_col[2], *r3_zb[2], *r3_target;  // a core's band: the picture, the depth
static SemaphoreHandle_t r3_taken;
static TaskHandle_t r3_drawer, r3_helper;
static volatile int r3_next;                     // … the next band
static volatile uint8_t r3_job;                // the helper's: 0 — the quads, 1 — the bands, 2 — go
static struct {
  uint32_t frames, work, work_max, geo, tris, slips, make_ms;
  unsigned free_kb, stack[2];
  int64_t from;
} r3_st;

static void r3_bands(int core) {
  for (;;) {
    const int b = __atomic_fetch_add(&r3_next, 1, __ATOMIC_RELAXED);
    if (b >= R3_H / R3_BAND) return;
    r3_band(b * R3_BAND, r3_col[core], r3_zb[core], r3_target, core);
  }
}
static void r3_help(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const uint8_t job = r3_job;
    if (job == 2) break;
    if (job) r3_bands(0);
    else soft3d::race_quads();
    xTaskNotifyGive(r3_drawer);
  }
  r3_st.stack[0] = uxTaskGetStackHighWaterMark(nullptr);
  xTaskNotifyGive(r3_drawer);
  vTaskDelete(nullptr);
}
static void r3_draw(void *) {
  r3_drawer = xTaskGetCurrentTaskHandle();
  const int64_t t = esp_timer_get_time();
  r3_make();
  r3_slow = 0;
  bool ok = r3_made;
  if (ok) {
    for (int c = 0; c < 2; c++) r3_col[c] = (uint16_t *)r3_hot(R3_W * R3_BAND * 2), r3_zb[c] = (uint16_t *)r3_hot(R3_W * R3_BAND * 2);
    ok = r3_col[0] && r3_zb[0] && r3_col[1] && r3_zb[1];
    ok = ok && xTaskCreatePinnedToCore(r3_help, "race2", 3584, nullptr, 3, &r3_helper, 0) == pdPASS;
    r3_again();
  }
  r3_st = {}, r3_st.make_ms = (esp_timer_get_time() - t) / 1000, r3_st.from = esp_timer_get_time();
  r3_st.free_kb = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  LOG("race: open in %u ms, internal free %u KB%s\n", (unsigned)r3_st.make_ms, r3_st.free_kb, !ok ? " — no memory" : r3_slow ? ", some of it slow" : "");
  int64_t prev = esp_timer_get_time();
  float over = 0;
  while (ok && r3_state == R3_RUN) {
    const int64_t t0 = esp_timer_get_time();
    // The step is in whole passes of the panel, as the frames are shown; what is over goes to the next one
    const float passes = (t0 - prev) * (60 / 1e6f) + over, whole = fminf(fmaxf((float)(int)(passes + 0.5f), 1), 6);
    over = fminf(fmaxf(passes - whole, -0.5f), 0.5f), prev = t0;
    r3_begin(r3_rest ? whole * (1 / 60.0f) : 0);
    r3_job = 0;
    xTaskNotifyGive(r3_helper);
    soft3d::race_quads();
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    soft3d::race_last();
    soft3d::frame_sort();
    const uint32_t geo = (uint32_t)(esp_timer_get_time() - t0);
    int to = 0;
    for (;; to++) {  // neither shown nor waiting (between the two reads one may become the other)
      const int r = r3_ready, s = r3_shown;
      if (to != r && to != s) break;
    }
    r3_target = r3_fb[to], r3_next = 0, r3_job = 1;
    xTaskNotifyGive(r3_helper);
    r3_bands(1);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const uint32_t work = (uint32_t)(esp_timer_get_time() - t0);
    r3_st.frames++, r3_st.work += work, r3_st.geo += geo;
    if (work > r3_st.work_max) r3_st.work_max = work;
    if ((uint32_t)soft3d::n_tri > r3_st.tris) r3_st.tris = soft3d::n_tri;
    r3_ready = to;
    while (r3_ready >= 0 && r3_state == R3_RUN) xSemaphoreTake(r3_taken, pdMS_TO_TICKS(50));  // the next begins when this one goes out: the wheel as it is then
  }
  if (r3_helper) r3_job = 2, xTaskNotifyGive(r3_helper), ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  r3_helper = nullptr;
  for (int c = 0; c < 2; c++) heap_caps_free(r3_col[c]), heap_caps_free(r3_zb[c]), r3_col[c] = r3_zb[c] = nullptr;
  r3_st.stack[1] = uxTaskGetStackHighWaterMark(nullptr);
  LOG("race: closed; stacks had %u and %u bytes left\n", r3_st.stack[0], r3_st.stack[1]);
  while (!ok && r3_state == R3_RUN) vTaskDelay(pdMS_TO_TICKS(50));
  r3_state = R3_IDLE;
  vTaskDelete(nullptr);
}

// ---------- The wheel ----------
static bool r3_imu;
static uint32_t r3_moved;  // when the hand last moved
static bool r3_known;
static float r3_up[3], r3_lean, r3_zero;

static void r3_sense(float dt) {
  HaloImu m;
  if (!halo_imu_read(m)) {  // (starting; or an About screen just closed put the sensor away: again)
    static uint32_t asked;
    if (halo_ms() - asked > 500) asked = halo_ms(), halo_imu_begin();
    return;
  }
  // QMI8658: +X — the top of the watch upright, +Y — its left. Held wide, turned left, the left end of the glass is +X
#ifdef HALO_FLIP
  const float a[3] = {-m.ax, -m.ay, m.az};
#else
  const float a[3] = {m.ax, m.ay, m.az};
#endif
  float far2 = 0;  // quick for a real move, slow for a tremble
  for (int i = 0; i < 3; i++) far2 += (a[i] - r3_up[i]) * (a[i] - r3_up[i]);
  const float tau = far2 > 0.02f ? 0.035f : 0.09f, k = r3_known ? dt * soft3d::rcp(tau + dt) : 1;
  for (int i = 0; i < 3; i++) r3_up[i] += (a[i] - r3_up[i]) * k;
  if (!r3_known || far2 > 0.0025f || fabsf(m.gx) + fabsf(m.gy) + fabsf(m.gz) > 25) r3_moved = halo_ms();
  r3_known = true;
  const float len = halo_sqrt(r3_up[0] * r3_up[0] + r3_up[1] * r3_up[1] + r3_up[2] * r3_up[2]);
  if (len < 0.3f) return;  // (falling: nothing to say)
  r3_lean = asinf(fmaxf(-1, fminf(1, r3_up[0] * soft3d::rcp(len)))) * 57.2958f;  // + the right end is down
  if (r3_ask) r3_ask = false, r3_zero = r3_lean;
  const float d = r3_lean - r3_zero, past = fabsf(d) - R3_DEAD, t = past <= 0 ? 0 : fminf(past * (1 / (R3_FULL - R3_DEAD)), 1);
  r3_tilt = d < 0 ? -t : t, r3_live = true;
}

static bool race_busy() { return r3_state == R3_RUN && r3_seen && halo_ms() - r3_seen < 300 && (r3_auto || halo_ms() - r3_moved < R3_STILL_S * 1000); }
static void race_tick(float dt) {  // every frame, whatever is on screen
  const bool want = r3_seen && halo_ms() - r3_seen < 300 && !race_off;
  if (!want) {
    if (r3_imu) r3_imu = false, halo_imu_end();  // (at once: the watch may be about to sleep, and motion must wake it)
    if (r3_state == R3_RUN) r3_state = R3_QUIT, xSemaphoreGive(r3_taken);
    return;
  }
  if (r3_state == R3_IDLE) {
    if (!r3_taken) r3_taken = xSemaphoreCreateBinary();
    r3_ready = -1, r3_known = r3_live = r3_ask = false, r3_tilt = 0, r3_moved = halo_ms(), r3_count = R3_COUNT_S;
    r3_shown = -1, r3_state = R3_RUN;
    if (!r3_taken || xTaskCreatePinnedToCore(r3_draw, "race", 4096, nullptr, 3, nullptr, 1) != pdPASS) return (void)(r3_state = R3_IDLE);
    halo_imu_begin(), r3_imu = true;
  }
  if (r3_state != R3_RUN) return;
  static bool turn;  // (the sensor — every second pass, as the frames: a reading is ~1 ms of the frame's task)
  if ((turn = !turn)) r3_sense(dt * 2);
  r3_finger = halo_finger.down;
  if (r3_finger) r3_moved = halo_ms();
  static float since;  // passes since the last one went out
  since += dt * 60;
  if (r3_rest && since > 2.5f && since - dt * 60 <= 2.5f) r3_st.slips++;
  if (r3_ready >= 0 && since > 1.5f && (r3_rest || r3_shown < 0)) {  // (on the move — a transition, a swipe back — the picture stands)
    since = 0;
    r3_shown = r3_ready, r3_ready = -1;
    xSemaphoreGive(r3_taken);
    halo_damage_all();
  }
}
#endif

static void race_build() {
  halo_command("race", [](const char *a) {
    while (*a == ' ') a++;
    if (!strcmp(a, "auto")) return r3_auto = !r3_auto, LOG("race: drives itself — %s\n", r3_auto ? "on" : "off"), (void)0;
#ifndef __EMSCRIPTEN__
    const float s = (esp_timer_get_time() - r3_st.from) / 1e6f, n = r3_st.frames ? r3_st.frames : 1;
    LOG("race: %s, %.1f fps; work %.1f ms (max %.1f), of it geometry %.1f; polygons up to %u; slips %u; lean %.1f of %.1f (sensor %s); "
        "%u KB slow; internal free %u KB (largest %u)\n", r3_state == R3_RUN ? "on" : "closed", r3_st.frames / s, r3_st.work / n / 1000,
        r3_st.work_max / 1000.0f, r3_st.geo / n / 1000, (unsigned)r3_st.tris, (unsigned)r3_st.slips, r3_lean, r3_zero, r3_live ? "on" : "silent",
        (unsigned)(r3_slow / 1024), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
        (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024));
    r3_st.frames = r3_st.work = r3_st.work_max = r3_st.geo = r3_st.tris = r3_st.slips = 0, r3_st.from = esp_timer_get_time();
#endif
  });
}

static void race_layout(const HaloView &v) {
  const HaloView was = r3_view;
  if (v.x != was.x || v.y != was.y || v.s != was.s || v.a != was.a)
    for (const HaloView *q : {&was, &v})
      if (q->a > 0.004f) halo_damage_f(halo_view_x(*q, 0) - 2, halo_view_y(*q, 0) - 2, halo_view_x(*q, HALO_W) + 2, halo_view_y(*q, HALO_H) + 2);
  r3_view = v;
  r3_rest = v.x == 0 && v.y == 0 && v.s == 1 && v.a >= 0.999f;
  if (v.a > 0.004f) r3_seen = halo_ms() | 1;
}

typedef uint32_t __attribute__((may_alias)) r3_u32;
static void race_draw() {
  const HaloView v = r3_view;
  const int sh = r3_shown;
  if (v.a <= 0.004f || sh < 0 || !r3_made) return;
  const uint16_t *fb = r3_fb[sh];
  if (v.x == 0 && v.y == 0 && v.s == 1 && v.a >= 0.999f) {
    const int n = hb.x1 - hb.x0 + 1;
    // Held wide the bands are tall and narrow (16 x 410): a row of the picture — two of the glass at once, by pairs
    if (!((hb.x0 | hb.y | n | hb.rows | hb.w) & 1) && !(R3_CROP_Y & 1) && !((uintptr_t)(halo_row(hb.y) + hb.x0) & 2)) {
      const uint16_t *s = fb + ((hb.y + R3_CROP_Y) >> 1) * R3_STRIDE + ((hb.x0 + R3_CROP_X) >> 1);
      r3_u32 *to = (r3_u32 *)(halo_row(hb.y) + hb.x0);
      const int m = n >> 1, next = hb.w >> 1;
      for (int r = hb.rows >> 1; r > 0; r--, s += R3_STRIDE, to += next * 2)
        for (int i = 0; i < m; i++) {
          const uint32_t p = s[i], q = p << 16 | p;
          to[i] = q, to[i + next] = q;
        }
      return;
    }
    for (int r = 0; r < hb.rows; r++) {
      const int gy = hb.y + r + R3_CROP_Y;
      uint16_t *to = halo_row(hb.y + r) + hb.x0;
      if (r && (gy & 1)) {  // the same row of the picture once more
        memcpy(to, to - hb.w, n * 2);
        continue;
      }
      const uint16_t *s = fb + (gy >> 1) * R3_STRIDE + ((hb.x0 + R3_CROP_X) >> 1);
      int x = 0;
      if (!((hb.x0 & 1) | ((uintptr_t)to & 2))) {  // (a pair of glass pixels — one write)
        r3_u32 *w = (r3_u32 *)to;
        for (; x + 1 < n; x += 2) {
          const uint32_t p = *s++;
          *w++ = p << 16 | p;
        }
      }
      if (!x && (hb.x0 & 1)) to[x++] = *s++;
      for (; x + 1 < n; x += 2) to[x] = to[x + 1] = *s++;
      if (x < n) to[x] = *s;
    }
    return;
  }
  // On the move: the nearest pixel, dimmed (over another screen — blended)
  const float x0 = halo_view_x(v, 0), y0 = halo_view_y(v, 0), k = soft3d::rcp(v.s);
  const int ax = max((int)hb.x0, (int)(x0 + 0.5f)), bx = min((int)hb.x1, (int)(halo_view_x(v, HALO_W) - 0.5f));
  const int step = (int)(k * 32768), al = (int)(halo_clamp01(v.a) * 256);
  if (ax > bx) return;
  for (int r = 0; r < hb.rows; r++) {
    const int y = hb.y + r;
    const float gy = (y + 0.5f - y0) * k;
    if (gy < 0 || gy >= HALO_H) continue;
    const uint16_t *s = fb + (((int)gy + R3_CROP_Y) >> 1) * R3_STRIDE;
    uint16_t *to = halo_row(y) + ax;
    int gx = (int)(((ax + 0.5f - x0) * k + R3_CROP_X) * 32768);
    for (int x = ax; x <= bx; x++, to++, gx += step) {
      const int c = gx >> 16;
      if (c < 0 || c >= R3_W) continue;
      const uint32_t p = HALO_PX(s[c]);
      if (al >= 256) *to = s[c];
      else if (v.over) halo_blend(to, p >> 11, p >> 5 & 63, p & 31, al);
      else *to = HALO_PX((uint16_t)(((p >> 11) * al >> 8) << 11 | ((p >> 5 & 63) * al >> 8) << 5 | ((p & 31) * al >> 8)));
    }
  }
}
#endif
