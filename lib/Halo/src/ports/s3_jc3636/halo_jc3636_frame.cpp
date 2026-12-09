// Halo frame engine: on each TE tick, renders and sends only bands with dirty spans.
//
//   frame task (core 1)                            helper (core 0)
//     waits for TE
//     dirty spans from previous update -> bands with changes
//     for each: buffer (waits on semaphore) --->     right half (if span is wide): black fill + draw
//               left half: black fill + draw
//               waits for helper <---                done
//               queues to DMA (non-blocking)
//     waits until all bands finish transferring
//     update(dt) — next frame; if nothing changed, the next frame is not drawn at all
//
// Within a band, only the dirty column spans are redrawn and sent, not the entire circle.
//
// Tear-free rendering (the panel scans its GRAM top-to-bottom 60 times/s, ~34 us/row, starting at the end of the TE
// blanking interval). All rows of one frame must land in the same scan pass; there are two strategies:
//   * ahead of the scan — light frame: write right after TE so each band finishes before the scan reaches it
//     (~0.6 ms for the top row, ~16 ms for the bottom). Lower latency from update to display;
//   * behind the scan — heavy frame: send each band only after the current scan has passed it so the next scan
//     displays the complete frame. Each band gets nearly the full 16.6 ms period, at one frame of extra latency.
// Selection is estimated from per-band draw costs (from recent frames) and bus queue time vs. each band's deadline.
//
// Smooth motion cadence (like Android Choreographer: animation time is anchored to display scan, not update time):
//   * animation timestamp is when the screen will show the frame: before update, decide which TE the frame starts on
//     and whether it chases the scan, then use that scan's start time. Using update time directly jittered with frame
//     cost (light frames ended 2 ms after TE, heavy ones at 10 ms), causing uneven motion steps;
//   * strategy does not flip mid-motion: switching ahead -> behind shows the previous frame twice; the reverse
//     (two frames in one scan) drops a frame. Once chasing, stay chasing until motion stops (0.1 s with no changes)
//     or frames are comfortably light for a while; when returning ahead, wait one extra TE so two frames never land
//     in the same scan pass.
#include <sdkconfig.h>
#if defined(HALO_BOARD_JC3636)  // this board's port: other boards build their own
#include "halo_jc3636.h"
#include "halo_spans.h"
#include <esp_timer.h>

#pragma GCC optimize("O3", "fast-math")

__thread HaloBand hb;
uint32_t hf_finger_t;

static HaloConfig cfg;
static HaloUpdate m_update;
static HaloDraw m_draw;

// ---------- Dirty tracking: up to HALO_SPANS column intervals per band (halo_spans.h) ----------
static HaloSpans dmg[HALO_BANDS];  // n = 0 means band is clean
static portMUX_TYPE dmg_mux = portMUX_INITIALIZER_UNLOCKED;
static int16_t chord_x0[HALO_BANDS], chord_x1[HALO_BANDS];  // screen circle chord per band (even .. odd)

static void chords() {
#ifndef HALO_ROUND  // the 2.06: a rectangle — every band is the whole width (its rounded corners are the panel's own)
  for (int b = 0; b < HALO_BANDS; b++) chord_x0[b] = 0, chord_x1[b] = (HALO_W - 1) | 1, dmg[b].n = 0;
  return;
#endif
  const float c = (HALO_W - 1) / 2.0f, R = HALO_W / 2.0f;
  for (int b = 0; b < HALO_BANDS; b++) {
    const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y);
    const float dy = (y <= c && y + rows >= c) ? 0 : fminf(fabsf(y - c), fabsf(y + rows - c));
    const float half = halo_sqrt(fmaxf(0, R * R - dy * dy)) + 2;
    chord_x0[b] = max(0, (int)(c - half)) & ~1;
    chord_x1[b] = min(HALO_W - 1, (int)(c + half)) | 1;
    dmg[b].n = 0;
  }
}

void halo_damage(int x0, int y0, int x1, int y1) {
  x0 = max(x0, 0), y0 = max(y0, 0), x1 = min(x1, HALO_W - 1), y1 = min(y1, HALO_H - 1);
  if (x0 > x1 || y0 > y1) return;
  portENTER_CRITICAL(&dmg_mux);
  for (int b = y0 / HALO_ROWS; b <= y1 / HALO_ROWS; b++) halo_spans_add(dmg[b], x0, x1);
  portEXIT_CRITICAL(&dmg_mux);
}

void halo_damage_f(float x0, float y0, float x1, float y1) {
  halo_damage(halo_floor(x0) - 1, halo_floor(y0) - 1, halo_floor(x1) + 2, halo_floor(y1) + 2);
}

void halo_damage_all() {
  halo_damage(0, 0, HALO_W - 1, HALO_H - 1);
}

// ---------- Animation clock ----------
static uint64_t m_clock;
static volatile bool vt_paused, vt_fixed;
static volatile int vt_steps;
static volatile float slowmo = 1;

uint32_t halo_us() {
  return (uint32_t)m_clock;
}
uint32_t halo_ms() {
  return (uint32_t)(m_clock / 1000);
}

// ---------- Frame recording (rec): incremental deltas over the previous frame ----------
// Records (even length): 'F' 0 seq(2) TE(4) start_us(4) clock_us(4) 0(4); 'S' 0 seq(2) y(2) x0(2)
// pixels(2) words(2) words...; 'E' 0 seq(2) frame_us(4) missed_TE(2) 0(2). RLE: word with bit 0x8000 =
// run of black pixels, otherwise that many literal pixels follow. Host reconstructs each frame over the previous one.
static uint8_t *rec_pool[2];
static uint32_t rec_cap, rec_len[2];
static volatile int rec_left;
static volatile bool rec_half, rec_cur, rec_over, rec_first;
static uint16_t rec_no;

static void rec_put(int pool, char kind, const uint32_t *v, int n32, uint16_t extra) {
  uint8_t *h = rec_pool[pool] + rec_len[pool];
  h[0] = kind, h[1] = 0;
  memcpy(h + 2, &rec_no, 2);
  memcpy(h + 4, v, n32 * 4);
  memcpy(h + 4 + n32 * 4, &extra, 2);
  h[6 + n32 * 4] = h[7 + n32 * 4] = 0;
  rec_len[pool] += 8 + n32 * 4;
}

static void __attribute__((noinline, noclone)) rec_band(int pool) {  // keep in flash: only used when recording
  const int step = rec_half ? 2 : 1;
  const int n = (hb.x1 - hb.x0) / step + 1;
  if (n <= 0) return;
  for (int r = 0; r < hb.rows; r++) {
    const int y = hb.y + r;
    if (rec_half && (y & 1)) continue;
    if (rec_len[pool] + 12 + n * 3 + 8 > rec_cap) {
      rec_over = true;
      return;
    }
    uint16_t *h = (uint16_t *)(rec_pool[pool] + rec_len[pool]);
    uint16_t *o = h + 6;
    const uint16_t *src = hb.buf + r * hb.w + (hb.x0 - hb.bx);
    for (int i = 0; i < n;) {
      int j = i;
      if (!src[i * step]) {
        while (j < n && !src[j * step] && j - i < 0x7FFF) j++;
        *o++ = 0x8000 | (j - i);
      } else {
        uint16_t *cnt = o++;
        while (j < n && src[j * step] && j - i < 0x7FFF) *o++ = src[j * step], j++;
        *cnt = j - i;
      }
      i = j;
    }
    const int words = o - (h + 6);
    h[0] = 'S', h[1] = rec_no, h[2] = y, h[3] = hb.x0, h[4] = n, h[5] = words;
    rec_len[pool] += 12 + words * 2;
  }
}

static void cmd_rec(const char *a) {
  if (!strncmp(a, "dump", 4)) {
    rec_left = 0;
    delay(40);
    if (!rec_pool[0] || !rec_pool[1]) rec_len[0] = rec_len[1] = 0;
    uint32_t sum = 0;
    for (int p = 0; p < 2; p++)
      for (uint32_t i = 0; i < rec_len[p]; i++) sum += rec_pool[p][i];
    halo_serial_binary(true);
    // 6th field = 1: frames are incremental deltas over the previous frame (record.py replays them in order)
    Serial.printf("REC %lu %lu %d %u %d 1\n", (unsigned long)rec_len[0], (unsigned long)rec_len[1], rec_half ? 2 : 1,
                  (unsigned)rec_no, HALO_W);
    for (int p = 0; p < 2; p++)
      for (uint32_t off = 0; off < rec_len[p];) off += Serial.write(rec_pool[p] + off, min<uint32_t>(rec_len[p] - off, 4096));
    Serial.printf("\nREC END %lu\n", (unsigned long)sum);
    halo_serial_binary(false);
    return;
  }
  if (!strncmp(a, "free", 4)) {
    rec_left = 0;
    delay(40);
    for (auto &p : rec_pool) free(p), p = nullptr;
    rec_cap = rec_len[0] = rec_len[1] = rec_no = 0;
    return;
  }
  int n = 0;
  float mb = 0;
  char mode[8] = "half";
  if (sscanf(a, "%d %7s %f", &n, mode, &mb) < 1 || n <= 0) {
    Serial.println("rec N [half|full] [MB] | rec dump | rec free");
    return;
  }
  rec_left = 0;
  delay(40);
  const uint32_t free_ps = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) + rec_cap * 2;
  uint32_t total = mb > 0 ? (uint32_t)(mb * 1048576) : 4u << 20;
  total = min<uint32_t>(total, free_ps > (3u << 19) ? free_ps - (3u << 19) : 0) & ~15u;
  if (total / 2 != rec_cap) {
    for (auto &p : rec_pool) free(p), p = nullptr;
    rec_cap = total / 2;
    for (auto &p : rec_pool) p = (uint8_t *)heap_caps_malloc(rec_cap, MALLOC_CAP_SPIRAM);
    if (!rec_pool[0] || !rec_pool[1]) {
      for (auto &p : rec_pool) free(p), p = nullptr;
      rec_cap = 0;
      LOG("rec: no memory\n");
      return;
    }
  }
  rec_len[0] = rec_len[1] = 0;
  rec_no = 0;
  rec_over = false;
  rec_half = strcmp(mode, "full") != 0;
  rec_first = true;
  rec_left = n;
  halo_damage_all();  // first recorded frame is full; subsequent frames are deltas
  LOG("rec: %d frames, %s, %lu KB\n", n, rec_half ? "half" : "full", (unsigned long)(rec_cap * 2 / 1024));
}

// ---------- Helper task on core 0 ----------
static SemaphoreHandle_t half_go, half_done;
static volatile int job_y, job_rows, job_x0, job_x1, job_bx, job_w;
static uint16_t *volatile job_buf;
static volatile uint32_t job_us;

static void clear_part() {  // fill our slice of the band with black
  const uint32_t c0 = hp_on ? esp_cpu_get_cycle_count() : 0;
  for (int r = 0; r < hb.rows; r++) memset(hb.buf + r * hb.w + (hb.x0 - hb.bx), 0, (hb.x1 - hb.x0 + 1) * 2);
  if (hp_on) hp_cyc[xPortGetCoreID()][HP_CLEAR] += esp_cpu_get_cycle_count() - c0;
}

static void helper_task(void *) {
  for (;;) {
    xSemaphoreTake(half_go, portMAX_DELAY);
    const uint32_t t0 = trace_now();
    hb = {job_buf, job_y, job_rows, job_x0, job_x1, job_bx, job_w};
    clear_part();
    m_draw();
    if (rec_cur) rec_band(0);
    job_us = trace_now() - t0;
    trace_span(TR_BAND, t0, job_y / HALO_ROWS, t0 + job_us);
    xSemaphoreGive(half_done);
  }
}

// ---------- Screenshot and benchmark: render full frame on a single core to memory ----------
static uint16_t *volatile shot_buf;
static volatile bool shot_req, shot_ready, bench_ring_req;

static void render_full(uint16_t *dst, bool swap) {  // dst: HALO_W x HALO_H in PSRAM
  // Keep the band buffer in internal RAM like a real frame, otherwise bench results are skewed by slow PSRAM writes
  static uint16_t *tmp = (uint16_t *)heap_caps_malloc(HALO_ROWS * HALO_W * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!tmp) return;
  const HaloBand saved = hb;
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {
    hb = {tmp, y, min(HALO_ROWS, HALO_H - y), 0, HALO_W - 1, 0, HALO_W};
    clear_part();
    m_draw();
    if (!dst) continue;
    for (int i = 0; i < hb.rows * HALO_W; i++) dst[y * HALO_W + i] = swap ? __builtin_bswap16(tmp[i]) : tmp[i];
  }
  hb = saved;
}

// ---------- Frame task ----------
struct Stats {
  uint32_t ticks, drawn, bands, px, sum_us, max_us, missed, update_us, update_max, chased, late;
};
static Stats stats, report;
static uint32_t hp_report[2][HP_PARTS];
static volatile bool report_ready;
static volatile int bright_req = -1, power_req = -1;
static volatile bool disp_on = true, boot_cmd, boot_long_cmd;
// halo_heavy: force the first frame that actually draws something to chase the scan. Waits up to 4 ticks because the
// first motion frame may not visibly change pixels yet (e.g. an overlay starting at alpha 0).
static volatile uint8_t heavy_req;
static int16_t split[HALO_BANDS];
// Frame sequence when each band's split was last updated: stale splits come from an unrelated screen, so reset to
// the midpoint after a full screen transition.
static uint32_t split_seq[HALO_BANDS], frame_seq;
// Per-band draw time from recent frames (us): middle bands with rings/digits are much heavier than edges, so a global
// average mispredicts. Measures draw only; bus queue wait is modeled separately in fits_ahead().
static float band_cost[HALO_BANDS];
static float us_per_px;  // bus pixel transfer time: QSPI 4 bits/clk, 2 bytes/pixel

// Estimate whether a frame fits ahead of the scan: each band must enter the bus before the scan reaches it. A band
// waits for a free buffer (draw stays at most nb buffers ahead of the bus), renders (past cost * k), and queues onto
// the bus. start = us elapsed since TE. When behind > 0 (one period), simulate chasing the current TE's scan so each
// band waits until the current scan passes it and must finish before the next scan arrives.
// Each span in a band uses its own buffer and bus window; band cost is split proportionally by width.
static bool fits_ahead(const HaloSpans *fd, float start, float blank, float row_us, float k, float behind = 0) {
  const int nb = hd_buffers();
  float draw = start + 100, bus = draw, ends[4] = {};  // ends: when each recent band's buffer becomes free
  int n = 0;
  for (int b = 0; b < HALO_BANDS; b++) {
    int xs0[HALO_SPANS], xs1[HALO_SPANS], m = 0, tw = 0;
    for (int i = 0; i < fd[b].n; i++) {
      const int x0 = max(fd[b].x0[i] & ~1, (int)chord_x0[b]), x1 = min(fd[b].x1[i] | 1, (int)chord_x1[b]);
      if (x0 <= x1) xs0[m] = x0, xs1[m] = x1, m++, tw += x1 - x0 + 1;
    }
#ifdef HALO_WINDOW_X0  // (one window from the row's first column to the last span's end: board.h)
    if (m) {
      for (int k = 1; k < m; k++) xs1[0] = max(xs1[0], xs1[k]);
      xs0[0] = chord_x0[b], m = 1, tw = xs1[0] - xs0[0] + 1;
    }
#endif
    const int rows = min(HALO_ROWS, HALO_H - b * HALO_ROWS);
    for (int i = 0; i < m; i++) {
      const int w = xs1[i] - xs0[i] + 1;
      if (n >= nb) draw = fmaxf(draw, ends[n % nb]);
      draw += band_cost[b] * k * w / tw + 20;
      float go = fmaxf(draw, bus);
      if (behind > 0) go = draw = fmaxf(go, blank + (b * HALO_ROWS + rows) * row_us + 40);
      if (go + 250 > behind + blank + b * HALO_ROWS * row_us) return false;
      bus = go + w * rows * us_per_px + 10;
      ends[n++ % nb] = bus;
    }
  }
  return true;
}

// Wait until timestamp t (us): sleep for long waits, use esp_timer for medium waits (~0.5 ms when chasing) so core 1
// stays idle instead of busy-waiting, and spin only for the final 60 us. Slightly late wakeups are safe when chasing
// because the next scan is far away (sending early would tear).
static TaskHandle_t wait_task;
static esp_timer_handle_t wait_timer;
static void wait_wake(void *) {
  xTaskNotifyGive(wait_task);
}

static void wait_until(uint32_t t) {
  int32_t left = (int32_t)(t - trace_now());
  if (left > 2500) vTaskDelay(pdMS_TO_TICKS(left / 1000 - 1)), left = (int32_t)(t - trace_now());
  if (left > 150 && wait_timer) {
    ulTaskNotifyTake(pdTRUE, 0);  // clear any stale notification
    if (esp_timer_start_once(wait_timer, left - 60) == ESP_OK) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5));
  }
  while ((int32_t)(t - trace_now()) > 0) {
  }
}

static void bench_ring();

static void frame_task(void *) {
  wait_task = xTaskGetCurrentTaskHandle();
  const esp_timer_create_args_t wa = {wait_wake, nullptr, ESP_TIMER_TASK, "halo_wait", false};
  if (esp_timer_create(&wa, &wait_timer) != ESP_OK) wait_timer = nullptr;
  for (auto &c : band_cost) c = 300;
  us_per_px = 4e6f / cfg.bus_hz;
  chords();
  halo_damage_all();
  halo_subpixel = false;
  m_update(1.0f / 60);
  uint32_t report_at = millis() + cfg.report_ms;
  bool frame_new = true;
  uint32_t frame_clock = 0;
  // Plan for the next frame (decided before update): which TE to start on, whether to chase, which scan will display
  // it and when. Scan s is the scan starting after TE number s.
  uint32_t plan_te = hd_te_count() + 1, plan_show = plan_te, show_t = trace_now(), last_show = 0;
  bool plan_chase = false, sticky = false;
  int roomy = 0;  // consecutive chasing frames that would easily fit ahead
  int still = 0;  // consecutive ticks with no damage
  uint32_t tick_te = 0;
  float lead_avg = 16000;  // average lead time from update to display, us
  for (;;) {
    // This board has no hardware TE pin; the display driver paces frames with a 60 Hz timer (halo_jc3636_display.cpp).
    // Waiting here is still mandatory: it is the only yield point in the priority-5 frame task on core 1, allowing
    // loop() and the idle task to run.
    hd_wait_te(plan_te, 50);
    const uint32_t te = hd_te_count();
    if (!stats.ticks && !report.ticks) hc_stage(6);  // first frame
    stats.ticks += te != tick_te;  // a frame chasing the in-progress scan shares the same TE period
    tick_te = te;
    if (bright_req >= 0) hd_set_brightness(bright_req), bright_req = -1;
    if (power_req >= 0) hd_set_power(power_req), power_req = -1;

    HaloSpans fd[HALO_BANDS];
    portENTER_CRITICAL(&dmg_mux);
    memcpy(fd, dmg, sizeof(fd));
    for (int b = 0; b < HALO_BANDS; b++) dmg[b].n = 0;
    portEXIT_CRITICAL(&dmg_mux);
    for (auto &d : fd) halo_spans_sort(d);

    const uint32_t t0 = trace_now();
    int bands = 0, px = 0;
    // Ahead or behind the scan: follow the plan, but fall back to chasing if ahead would miss (avoid tearing)
    const uint32_t te_t = hd_te_rise(), blank = hd_te_blank(), period = hd_te_period() ? hd_te_period() : 16650;
    const float row_us = (float)(period - blank) / HALO_H;
    const uint32_t scan = te_t + blank;  // scan start after this TE
#ifdef HALO_NO_TE
    // Without hardware TE the panel scan phase is unknown, so always send bands immediately ("ahead").
    const bool chase = false, light = false;
#else
    const bool chase = plan_chase || heavy_req || !fits_ahead(fd, t0 - te_t, blank, row_us, 1.15f);
    const bool light = chase && fits_ahead(fd, 0, blank, row_us, 1.5f);  // would fit ahead with margin
#endif
    rec_cur = rec_left > 0 && (frame_new || rec_first) && !rec_over && rec_len[1] + 64 < rec_cap;
    frame_seq++;
    int carry = -1;  // split column from the previous split band in this frame (after rebalancing)
    for (int b = 0; b < HALO_BANDS; b++) {
      // Clip dirty spans to the screen circle chord; band cost covers all of them
      int xs0[HALO_SPANS], xs1[HALO_SPANS], m = 0;
      for (int sp = 0; sp < fd[b].n; sp++) {
        const int x0 = max(fd[b].x0[sp] & ~1, (int)chord_x0[b]), x1 = min(fd[b].x1[sp] | 1, (int)chord_x1[b]);
        if (x0 <= x1) xs0[m] = x0, xs1[m] = x1, m++;
      }
#ifdef HALO_WINDOW_X0
      if (m) {
        for (int k = 1; k < m; k++) xs1[0] = max(xs1[0], xs1[k]);
        xs0[0] = chord_x0[b], m = 1;
      }
#endif
      if (!m) continue;
      if (!bands && rec_cur) {
        const uint32_t v[3] = {te, t0, frame_clock};
        rec_put(1, 'F', v, 3, 0);
        rec_first = false;
      }
      const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y);
      uint32_t band_us = 0;
      for (int sp = 0; sp < m; sp++) {
        const int x0 = xs0[sp], x1 = xs1[sp], w = x1 - x0 + 1;
        const uint32_t c0 = trace_now();
        // Two consecutive narrow spans: render one per core into separate buffers, then queue in order
        const bool pair = cfg.two_cores && w < 160 && sp + 1 < m && xs1[sp + 1] - xs0[sp + 1] + 1 < 160 && hd_buffers() >= 2;
        if (pair) {
          const int x2 = xs0[sp + 1], w2 = xs1[sp + 1] - x2 + 1;
          uint16_t *buf, *buf2;
          hd_buffer2(&buf, &buf2);
          job_buf = buf2, job_y = y, job_rows = rows, job_x0 = x2, job_x1 = xs1[sp + 1], job_bx = x2, job_w = w2;
          xSemaphoreGive(half_go);
          hb = {buf, y, rows, x0, x1, x0, w};
          clear_part();
          m_draw();
          if (rec_cur) rec_band(1);
          const uint32_t c1 = trace_now();
          trace_span(TR_BAND, c0, b, c1);
          xSemaphoreTake(half_done, portMAX_DELAY);
          const uint32_t c2 = trace_now();
          if (c2 - c1 >= 5) trace_span(TR_WAIT_HALF, c1, b, c2);
          band_us += c2 - c0;
          if (chase) wait_until(scan + (uint32_t)((y + rows) * row_us) + 40);  // wait until current scan passes band
          hd_send(x0, y, w, rows);
          hd_send(x2, y, w2, rows);
          bands += 2, px += (w + w2) * rows;
          sp++;
          continue;
        }
        uint16_t *buf = hd_buffer();
        if (cfg.two_cores && w >= 160) {  // wide span: split across both cores, shifting the split toward lighter side
          // Reuse this band's previous split if fresh (within 3 frames); otherwise inherit from the band above in this
          // frame (vertical content tends to be similar), falling back to the midpoint.
          const bool fresh = frame_seq - split_seq[b] <= 3;
          int sx = fresh && split[b] > x0 + 32 && split[b] < x1 - 32 ? split[b]
                   : carry >= 0                                       ? constrain(carry, x0 + 32, x1 - 32) & ~1
                                                                      : ((x0 + x1) / 2) & ~1;
          job_buf = buf, job_y = y, job_rows = rows, job_x0 = sx, job_x1 = x1, job_bx = x0, job_w = w;
          xSemaphoreGive(half_go);
          hb = {buf, y, rows, x0, sx - 1, x0, w};
          clear_part();
          m_draw();
          if (rec_cur) rec_band(1);
          const uint32_t c1 = trace_now();
          trace_span(TR_BAND, c0, b, c1);
          xSemaphoreTake(half_done, portMAX_DELAY);
          const uint32_t c2 = trace_now();
          if (c2 - c1 >= 5) trace_span(TR_WAIT_HALF, c1, b, c2);
          const int left = c1 - c0, right = job_us, tot = left + right;
          const int step = tot > 0 ? constrain((int)((left - right) * (float)w / (2.0f * tot)), -64, 64) : 0;
          split[b] = constrain(sx - step, x0 + 32, x1 - 32) & ~1, split_seq[b] = frame_seq, carry = split[b];
        } else {
          hb = {buf, y, rows, x0, x1, x0, w};
          clear_part();
          m_draw();
          if (rec_cur) rec_band(1);
          trace_span(TR_BAND, c0, b);
        }
        band_us += trace_now() - c0;
        if (chase) wait_until(scan + (uint32_t)((y + rows) * row_us) + 40);  // wait until current scan passes band
        hd_send(x0, y, w, rows);
        bands++, px += w * rows;
      }
      band_cost[b] = band_cost[b] * 0.5f + 0.5f * (float)band_us;
    }
    uint32_t frame_us = 0, missed = 0;
    if (heavy_req) heavy_req = bands ? 0 : heavy_req - 1;
    if (bands) {
      const uint32_t f0 = trace_now();
      hd_wait_idle();
      trace_span(TR_FINISH, f0);
      frame_us = trace_now() - t0;
      missed = (int32_t)(te - plan_te) > 0 ? te - plan_te : 0;  // frame started later than its planned TE
      trace_span(TR_FRAME, t0, min(missed, (uint32_t)255) | (chase ? 256 : 0), t0 + frame_us);
      stats.drawn++, stats.bands += bands, stats.px += px, stats.sum_us += frame_us, stats.missed += missed;
      stats.chased += chase;
      stats.max_us = max(stats.max_us, frame_us);
      // Shown on a different scan than its animation timestamp targeted (missed ahead deadline or started late)
      last_show = te + chase;
      stats.late += last_show != plan_show;
      // Stay chasing until motion settles; switch back ahead only after 0.5 s of consecutive light frames
      roomy = light ? roomy + 1 : 0;
      sticky = chase && roomy < 30;
      still = 0;
    } else if (++still >= 6) {
      // Idle for 0.1 s: safe to switch back to ahead unnoticed. Don't reset on a single empty tick because slow
      // spring tails can pause for 1-3 ticks between sub-pixel steps.
      sticky = false, roomy = 0;
    }
    if (rec_cur && bands) {
      if (!rec_over) {
        const uint32_t v[1] = {frame_us};
        rec_put(1, 'E', v, 1, missed);
        rec_no++;
      }
      if (rec_over || --rec_left <= 0) {
        if (rec_over) LOG("rec: memory is full after %u frames\n", (unsigned)rec_no);
        rec_left = 0;
      }
    }
    rec_cur = false;
    hp_frame_end();  // handle deferred halo_sleep() here now that the frame is on screen and the bus is idle

    // Plan the next frame: start on the nearest TE (immediately if one already arrived), keeping the current strategy.
    // Never schedule two frames into the same scan pass: switching from behind to ahead waits one extra TE.
    const uint32_t p0 = trace_now();
    uint32_t te_now, te_now_t;
    hd_te_snapshot(&te_now, &te_now_t);
    plan_chase = sticky;
    plan_te = te_now != te ? te_now : te_now + 1;
    if ((int32_t)(plan_te + plan_chase - last_show) <= 0) plan_te = last_show + 1 - plan_chase;
    plan_show = plan_te + plan_chase;
    // Animation timestamp = start of the scan that will display this frame; fall back to local clock if TE is silent
    const uint32_t te_per = hd_te_period(), show_prev = show_t;
    show_t = te_per ? te_now_t + (plan_show - te_now) * te_per + hd_te_blank() : p0;
    trace_mark(TR_CLOCK, (uint16_t)constrain((int32_t)(show_t - p0), 0, 65535), plan_chase);
    // Sample finger position at (average update-to-display lead + 8 ms) before display: matches frame cadence and
    // falls smoothly between ~10 ms touch reports. Uses the running average so frame cost jitter doesn't jitter input.
    lead_avg += (constrain((int32_t)(show_t - p0), 0, 50000) - lead_avg) * 0.05f;
    hf_finger_t = show_t - (uint32_t)(lead_avg + 8000);
    // Virtual clock: when paused, advance only on explicit step commands (1/60 s per step)
    float dt = constrain((int32_t)(show_t - show_prev) / 1e6f, 0.001f, 0.1f);
    frame_new = !vt_paused || vt_steps > 0;
    if (vt_paused && frame_new) vt_steps--, trace_mark(TR_STEP, vt_steps);
    if (vt_paused || vt_fixed) dt = 1.0f / 60;
    if (frame_new) {
      m_clock += (uint32_t)(dt * 1e6f + 0.5f);
      frame_clock = (uint32_t)m_clock;
      halo_subpixel = false;  // reset each frame; callers opt in during update()
      m_update(vt_paused || vt_fixed ? dt : dt * slowmo);
      const uint32_t u = trace_now() - p0;
      trace_span(TR_PREPARE, p0, 0, p0 + u);
      stats.update_us += u, stats.update_max = max(stats.update_max, u);
    }
    // If a frame planned ahead of the next scan won't fit ahead (halo_heavy hint or cost estimate), start it
    // immediately chasing the in-progress scan so it still lands on the same target scan without duplicating a frame.
    if (!plan_chase && plan_te == te_now + 1 && te_per) {
      HaloSpans dd[HALO_BANDS];
      portENTER_CRITICAL(&dmg_mux);
      memcpy(dd, dmg, sizeof(dd));
      portEXIT_CRITICAL(&dmg_mux);
      bool any = false;
      for (int b = 0; b < HALO_BANDS; b++) any |= dd[b].n > 0;
      const uint32_t bl = hd_te_blank();
      const float rus = (float)(te_per - bl) / HALO_H;
      uint32_t te_c, te_c_t;
      hd_te_snapshot(&te_c, &te_c_t);
      // Band costs may be from the previous screen (which is why halo_heavy exists), so check chasing with 1.5x margin
      if (any && te_c == te_now && (heavy_req || !fits_ahead(dd, 30, bl, rus, 1.15f)) &&
          fits_ahead(dd, (float)(trace_now() - te_c_t) + 50, bl, rus, 1.5f, (float)te_per))
        plan_te = te_now, plan_chase = true;
    }
    if (shot_req) {
      render_full(shot_buf, true);
      shot_req = false, shot_ready = true;
    }
    if (bench_ring_req) bench_ring(), bench_ring_req = false;
    if (cfg.report_ms && (int32_t)(millis() - report_at) >= 0) {
      // After sleep, millis() jumps forward: don't emit catch-up reports every frame
      report_at = (int32_t)(millis() - report_at) >= cfg.report_ms ? millis() + cfg.report_ms : report_at + cfg.report_ms;
      if (!report_ready) {
        report = stats, report_ready = true;
        memcpy(hp_report, hp_cyc, sizeof(hp_report));
      }
      stats = {};
      memset(hp_cyc, 0, sizeof(hp_cyc));
    }
    halo_trace_pump();
  }
}

// ---------- Serial commands ----------
static void cmd_shot(const char *) {
  if (!shot_buf) shot_buf = (uint16_t *)heap_caps_malloc(HALO_W * HALO_H * 2, MALLOC_CAP_SPIRAM);
  if (!shot_buf) return;
  shot_ready = false, shot_req = true;
  const uint32_t t0 = millis();
  while (!shot_ready && millis() - t0 < 1000) delay(2);
  if (shot_ready) hc_send_image(shot_buf, HALO_W, HALO_H);
}

// bench ring — benchmark one ring (r=100, thickness=20) and rounded rects into an internal band: cycles per pixel
static void bench_ring() {
  static uint16_t *tmp = (uint16_t *)heap_caps_malloc(HALO_ROWS * HALO_W * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  const HaloBand saved = hb;
  const float area = 2 * HALO_PI * 100 * 20;
  struct V {
    const char *name;
    float frac;
    uint32_t track;
  } vs[] = {{"full", 1, 0}, {"arc 0.7", 0.7f, 0}, {"arc 0.7 + track", 0.7f, 0x303030}, {"arc 0.3 + track", 0.3f, 0x303030}};
  for (auto &v : vs) {
    uint32_t cyc = 0;
    for (int y = 0; y < HALO_H; y += HALO_ROWS) {
      hb = {tmp, y, min(HALO_ROWS, HALO_H - y), 0, HALO_W - 1, 0, HALO_W};
      const uint32_t c0 = esp_cpu_get_cycle_count();
      halo_ring(HALO_W / 2, HALO_H / 2, 100, 20, v.frac, 0xFF3060, v.track);
      cyc += esp_cpu_get_cycle_count() - c0;
    }
    LOG("bench ring %s: %.2f ms, %.0f cycles/px\n", v.name, cyc / 240000.0f, cyc / area);
  }
  struct R {
    const char *name;
    float x0, y0, x1, y1, r, a;
  } rs[] = {{"panel r120", 0, -100, HALO_W, HALO_H - 100, 120, 1}, {"row 300x62 r31", 83, 200, 383, 262, 31, 1},
            {"row 300x62 r31 alpha 0.5", 83, 200, 383, 262, 31, 0.5f}};
  for (auto &v : rs) {
    uint32_t cyc = 0;
    for (int y = 0; y < HALO_H; y += HALO_ROWS) {
      hb = {tmp, y, min(HALO_ROWS, HALO_H - y), 0, HALO_W - 1, 0, HALO_W};
      const uint32_t c0 = esp_cpu_get_cycle_count();
      halo_rrect(v.x0, v.y0, v.x1, v.y1, v.r, 0x202024, v.a);
      cyc += esp_cpu_get_cycle_count() - c0;
    }
    const float area = (v.x1 - v.x0) * (fminf(v.y1, HALO_H) - fmaxf(v.y0, 0));
    LOG("bench rrect %s: %.2f ms, %.1f cycles/px\n", v.name, cyc / 240000.0f, cyc / area);
  }
  hb = saved;
}

static volatile bool bench_req;
static void cmd_bench(const char *a) {  // render full frame on one core without display output to measure draw cost
  if (!strcmp(a, "ring")) {  // run inside frame_task between frames so nothing preempts it
    bench_ring_req = true;
    return;
  }
  static uint16_t *dummy;
  vt_paused = true;  // freeze state while measuring
  delay(40);
  const uint32_t t0 = trace_now();
  for (int k = 0; k < 5; k++) render_full(dummy, false);
  LOG("bench: full frame on one core %.2f ms\n", (trace_now() - t0) / 5000.0f);
  vt_paused = false;
}

void halo_heavy() {
  heavy_req = 4;
}

void halo_brightness(uint8_t level) {
  bright_req = level;
}

void halo_display_on(bool on) {
  disp_on = on, power_req = on;
}

bool halo_display_is_on() {
  return disp_on;
}

// BOOT button — GPIO0 (active low): counts as a click after two pressed frames following two released frames
// (debounce is shorter than one frame). The serial "boot" command injects the same event. Holding longer than
// HALO_BOOT_LONG_MS also triggers halo_boot_long(), including for a press that woke the board.
static bool boot_swallow;  // BOOT woke the board (halo_power.cpp): suppress the initial click event
static bool boot_down, boot_long_done = true;
static uint32_t boot_down_ms;

void hf_swallow_boot() {
  boot_swallow = true;
}

bool halo_boot_click() {
  static uint8_t hist = 0xFF;
  hist = hist << 1 | (gpio_get_level(GPIO_NUM_0) ? 1 : 0);
  if (boot_cmd) return boot_cmd = false, true;
  if (boot_swallow) boot_swallow = false, boot_down = true, boot_down_ms = millis(), boot_long_done = false;
  if (!boot_down && (hist & 3) == 0) return boot_down_ms = millis(), boot_long_done = false, boot_down = true;
  if (boot_down && (hist & 3) == 3) boot_down = false, boot_long_done = true;
  return false;
}

bool halo_boot_long() {
  if (boot_long_cmd) return boot_long_cmd = false, true;
  if (boot_long_done || !boot_down || millis() - boot_down_ms < HALO_BOOT_LONG_MS) return false;
  return boot_long_done = true;
}

bool halo_begin(HaloUpdate update, HaloDraw draw, const HaloConfig &c) {
  cfg = c;
  m_update = update;
  m_draw = draw;
  hc_begin(cfg.name);
  if (hc_safe_mode()) return false;
  if (!hd_begin(cfg.bus_hz, cfg.buffers, cfg.brightness)) return hc_boot_done(), false;
  hc_stage(4);
  if (cfg.touch) ht_begin();
  pinMode(0, INPUT_PULLUP);  // BOOT button
  hc_stage(5);
  hc_boot_done();
  hu_begin();
  half_go = xSemaphoreCreateBinary();
  half_done = xSemaphoreCreateBinary();
  halo_trace_name(TR_FRAME, "frame", 'X');
  halo_trace_name(TR_PREPARE, "prepare", 'X');
  halo_trace_name(TR_BAND, "band", 'X');
  halo_trace_name(TR_WAIT_HALF, "wait right half", 'X');
  halo_trace_name(TR_FINISH, "last band out", 'X');
  halo_trace_name(TR_REC, "rec", 'X');
  halo_trace_name(TR_STEP, "step", 'i');
  halo_trace_name(TR_CLOCK, "clock", 'i');  // before update: us until display shows frame; 1 = chasing scan
  halo_command("shot", cmd_shot);
  halo_command("bench", cmd_bench);
  halo_command("rec", cmd_rec);
  halo_command("pause", [](const char *) { vt_steps = 0, vt_paused = true; });
  halo_command("resume", [](const char *) { vt_steps = 0, vt_paused = false; });
  halo_command("step", [](const char *a) { vt_steps += max(1, atoi(a)), vt_paused = true; });
  halo_command("clock", [](const char *a) { vt_fixed = !strcmp(a, "fixed"); });
  halo_command("slow", [](const char *a) { slowmo = 1 / constrain(atof(a), 1.0f, 100.0f); });
  halo_command("bright", [](const char *a) { halo_brightness(atoi(a)); });
  halo_command("boot", [](const char *a) { (strstr(a, "long") ? boot_long_cmd : boot_cmd) = true; });
  halo_command("redraw", [](const char *) { halo_damage_all(); });
  halo_command("prof", [](const char *) { hp_on = !hp_on; });
  if (cfg.two_cores) xTaskCreatePinnedToCore(helper_task, "halo_helper", 4096, nullptr, 10, nullptr, 0);
  xTaskCreatePinnedToCore(frame_task, "halo_frames", 6144, nullptr, 5, nullptr, 1);
  LOG("halo: started, free internal %u KB, psram %u KB\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024,
      heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
  return true;
}

void halo_loop() {
  hc_loop();
  if (report_ready) {
    const Stats &s = report;
    const float sec = cfg.report_ms / 1000.0f;
    if (s.drawn)
      LOG("%s: %.0f fps drawn of %.0f (%lu%% behind the scan), frame %.2f ms (max %.2f), %.1f bands %.0f%% of "
          "screen, update %.2f ms (max %.2f), missed %lu, late %lu\n", cfg.name, s.drawn / sec, s.ticks / sec,
          (unsigned long)(100 * s.chased / s.drawn), s.sum_us / 1000.0f / s.drawn, s.max_us / 1000.0f,
          (float)s.bands / s.drawn, 100.0f * s.px / s.drawn / (HALO_W * HALO_H),
          s.update_us / 1000.0f / max((uint32_t)1, s.ticks), s.update_max / 1000.0f, (unsigned long)s.missed,
          (unsigned long)s.late);
    else
      LOG("%s: idle (%.0f ticks/s), update %.2f ms\n", cfg.name, s.ticks / sec, s.update_us / 1000.0f / max((uint32_t)1, s.ticks));
    if (hp_on && s.drawn) {  // ms per drawn frame: core 1 / core 0
      static const char *const N[HP_PARTS] = {"text", "mask", "image", "rrect", "circle", "ring", "arc", "edge", "pixels", "clear", "-"};
      char line[280];
      for (int half = 0; half < 2; half++) {  // split into two lines so LOG doesn't truncate the tail
        int n = snprintf(line, sizeof(line), "%s prof ms/frame (core1/core0):", cfg.name);
        for (int i = half ? 6 : 0; i < (half ? HP_PARTS - 1 : 6); i++)
          n += snprintf(line + n, sizeof(line) - n, " %s %.2f/%.2f", N[i], hp_report[1][i] / 240000.0f / s.drawn,
                        hp_report[0][i] / 240000.0f / s.drawn);
        LOG("%s\n", line);
      }
    }
    report_ready = false;
  }
  delay(5);
}

#endif  // HALO_BOARD_JC3636
