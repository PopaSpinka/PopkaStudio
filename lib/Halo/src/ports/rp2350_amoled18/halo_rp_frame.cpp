// The RP2350 board's frame engine: the ESP32-S3 port's (ports/s3_amoled175/halo_frame.cpp tells its reasons at length),
// for one upright rectangle with a TE line.
//
//   the frame task (core 1)                        the helper (core 0)
//     waits for TE
//     the last update's changes → bands
//     each: a buffer (a semaphore) ───────→          the right part of a wide band: black, draw
//           the left part: black, draw
//           waits for the helper ←──────             done
//           into the DMA queue (does not wait)
//     waits till all of it is out
//     update(dt) — the next frame; nothing changed — it is not drawn at all
//
// No tearing: the panel passes over its memory top to bottom 59 times a second, starting at the end of the TE pause. A
// frame's rows must be shown by one and the same pass, so it is either sent ahead of it (a light frame: right after TE,
// each band before the pass comes to it) or behind it (a heavy one: a band goes once the pass is past it, and the next
// pass shows the frame whole — a pass later). Which — by an estimate from the bands' costs in the last frames; once
// behind, it stays behind till the motion stops. The time an animation is counted for is the start of the pass that
// will show the frame, not when update runs: even steps however long a frame takes.
//
// A band's change is one span here, from the row's first column (board.h HALO_WINDOW_X0: the panel misdraws the first
// column of a window that starts inside a row).
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <pico/time.h>

#pragma GCC optimize("O3", "fast-math")

HALO_TLS HaloBand hb;
uint32_t hf_finger_t;

static HaloConfig cfg;
static HaloUpdate m_update;
static HaloDraw m_draw;

// ---------- What changed: the last column of each band's change (-1 — the band is clean) ----------
static int16_t dmg[HALO_BANDS];
static portMUX_TYPE dmg_mux = portMUX_INITIALIZER_UNLOCKED;

void halo_damage(int x0, int y0, int x1, int y1) {
  x0 = max(x0, 0), y0 = max(y0, 0), x1 = min(x1, HALO_W - 1), y1 = min(y1, HALO_H - 1);
  if (x0 > x1 || y0 > y1) return;
  x1 |= 1;  // (a window ends on an odd column)
  portENTER_CRITICAL(&dmg_mux);
  for (int b = y0 / HALO_ROWS; b <= y1 / HALO_ROWS; b++) dmg[b] = max<int>(dmg[b], x1);
  portEXIT_CRITICAL(&dmg_mux);
}
void halo_damage_f(float x0, float y0, float x1, float y1) {
  halo_damage(halo_floor(x0) - 1, halo_floor(y0) - 1, halo_floor(x1) + 2, halo_floor(y1) + 2);
}
void halo_damage_all() {
  halo_damage(0, 0, HALO_W - 1, HALO_H - 1);
}

// ---------- Animation time ----------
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

// ---------- The helper on core 0 ----------
static SemaphoreHandle_t half_go, half_done;
static volatile int job_y, job_rows, job_x0, job_x1, job_w;
static uint16_t *volatile job_buf;
static volatile uint32_t job_us;

static void __not_in_flash_func(clear_part)() {  // the part's black ground: 32 bytes a store (the library's memset — a word)
  const uint32_t c0 = hp_on ? esp_cpu_get_cycle_count() : 0;
  const int n = (hb.x1 - hb.x0 + 1) / 2;  // (words: a part is an even number of columns from an even one)
  uint32_t *row = (uint32_t *)(hb.buf + (hb.x0 - hb.bx));
  for (int r = 0; r < hb.rows; r++, row += hb.w / 2) {
    uint32_t *p = row, *const e8 = row + (n & ~7), *const e = row + n;
    pico_default_asm_volatile(
        "movs r0, #0\n movs r1, #0\n movs r2, #0\n movs r3, #0\n movs r4, #0\n movs r5, #0\n mov r8, #0\n mov r9, #0\n"
        "b 2f\n"
        "1: stmia %0!, {r0-r5, r8, r9}\n"
        "2: cmp %0, %1\n"
        "blo 1b\n"
        : "+r"(p) : "r"(e8) : "r0", "r1", "r2", "r3", "r4", "r5", "r8", "r9", "cc", "memory");
    while (p < e) *p++ = 0;
  }
  if (hp_on) hp_cyc[get_core_num()][HP_CLEAR] += esp_cpu_get_cycle_count() - c0;
}

static void helper_task(void *) {
  for (;;) {
    xSemaphoreTake(half_go, portMAX_DELAY);
    const uint32_t t0 = trace_now();
    hb = {job_buf, job_y, job_rows, job_x0, job_x1, 0, job_w};
    clear_part();
    m_draw();
    job_us = trace_now() - t0;
    trace_span(TR_BAND, t0, job_y / HALO_ROWS, t0 + job_us);
    xSemaphoreGive(half_done);
  }
}

// ---------- A screenshot, a measurement: by one core, off the panel ----------
static uint16_t *volatile shot_buf;
static volatile int shot_y = -1, bench_n;

static void render_band(uint16_t *to, int y) {
  const HaloBand saved = hb;
  hb = {to, y, min(HALO_ROWS, HALO_H - y), 0, HALO_W - 1, 0, HALO_W};
  clear_part();
  m_draw();
  hb = saved;
}

// ---------- The frame task ----------
struct Stats {
  uint32_t ticks, drawn, bands, px, sum_us, max_us, missed, update_us, update_max, chased, late;
};
static Stats stats, report;
static uint32_t hp_report[2][HP_PARTS];
static volatile bool report_ready;
static volatile int bright_req = -1, power_req = -1, raw_req = -1;  // (raw: cmd << 9 | has data << 8 | data)
static volatile bool disp_on = true, boot_cmd, boot_long_cmd;
static volatile uint8_t heavy_req;  // halo_heavy: waits up to 4 ticks for the first frame that draws something
static int16_t split[HALO_BANDS];   // where a band's two parts meet: moved to where both take as long
static uint32_t split_seq[HALO_BANDS], frame_seq;
static float band_cost[HALO_BANDS];  // µs a band took to draw in the last frames
static float us_per_px;

// Would this frame go ahead of the pass: each band out before the pass comes to it (behind — a period: behind the pass
// that runs now, and before the next one). start — µs since TE; k — the costs' margin
static bool fits_ahead(const int16_t *fd, float start, float blank, float row_us, float k, float behind = 0) {
  const int nb = hd_buffers();
  float draw = start + 100, bus = draw, ends[4] = {};
  int n = 0;
  for (int b = 0; b < HALO_BANDS; b++) {
    if (fd[b] < 0) continue;
    const int rows = min(HALO_ROWS, HALO_H - b * HALO_ROWS);
    if (n >= nb) draw = fmaxf(draw, ends[n % nb]);
    draw += band_cost[b] * k + 20;
    float go = fmaxf(draw, bus);
    if (behind > 0) go = draw = fmaxf(go, blank + (b * HALO_ROWS + rows) * row_us + 40);
    if (go + 250 > behind + blank + b * HALO_ROWS * row_us) return false;
    bus = go + (fd[b] + 1) * rows * us_per_px + 10;
    ends[n++ % nb] = bus;
  }
  return true;
}

// Wait till t (µs): long — asleep, the last 60 µs — in a loop. Late is no harm (the next pass is far), early is a tear
static TaskHandle_t wait_task;
static int64_t __not_in_flash_func(wait_wake)(alarm_id_t, void *) {
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(wait_task, &woken);
  portYIELD_FROM_ISR(woken);
  return 0;
}
static void wait_until(uint32_t t) {
  int32_t left = (int32_t)(t - trace_now());
  if (left > 40000) return;  // (longer than two passes: wrong numbers, not a wait)
  if (left > 2500) vTaskDelay(pdMS_TO_TICKS(left / 1000 - 1)), left = (int32_t)(t - trace_now());
  if (left > 150) {
    ulTaskNotifyTake(pdTRUE, 0);
    if (add_alarm_in_us(left - 60, wait_wake, nullptr, true) > 0) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5));
  }
  while ((int32_t)(t - trace_now()) > 0) tight_loop_contents();
}

static void frame_task(void *) {
  wait_task = xTaskGetCurrentTaskHandle();
  for (auto &c : band_cost) c = 300;
  us_per_px = 4e6f / hd_bus_hz();
  for (auto &d : dmg) d = -1;
  halo_damage_all();
  halo_subpixel = false;
  m_update(1.0f / 60);
  uint32_t report_at = millis() + cfg.report_ms;
  // The next frame's plan (made before update): the TE it starts from, ahead of the pass or behind it, the pass that
  // shows it and when. Pass s is the one after TE number s
  uint32_t plan_te = hd_te_count() + 1, plan_show = plan_te, show_t = trace_now(), last_show = 0;
  bool plan_chase = false, sticky = false;
  int roomy = 0;  // frames in a row behind that would easily have gone ahead
  int still = 0;  // ticks in a row with nothing changed
  uint32_t tick_te = 0;
  float lead_avg = 16000;  // from a frame's update to its showing, µs, on average
  for (;;) {
    hd_wait_te(plan_te, 50);
    hc_alive();
    const uint32_t te = hd_te_count();
    if (!stats.ticks && !report.ticks) hc_stage(6);  // the first frame
    stats.ticks += te != tick_te;
    tick_te = te;
    if (bright_req >= 0) hd_set_brightness(bright_req), bright_req = -1;
    if (power_req >= 0) {
      const bool on = power_req;
      power_req = -1;
      hd_set_power(on);
      if (on) halo_damage_all();  // (back from Sleep In: the whole picture again)
    }
    if (raw_req >= 0) hd_raw_cmd((uint8_t)(raw_req >> 9), raw_req & 0x100 ? raw_req & 0xFF : -1), raw_req = -1;

    int16_t fd[HALO_BANDS];
    portENTER_CRITICAL(&dmg_mux);
    memcpy(fd, dmg, sizeof(fd));
    for (auto &d : dmg) d = -1;
    portEXIT_CRITICAL(&dmg_mux);

    const uint32_t t0 = trace_now();
    int bands = 0, px = 0;
    const uint32_t te_t = hd_te_rise(), per = hd_te_period(), period = per >= 8000 && per <= 25000 ? per : 16900,
                   blank = min(hd_te_blank(), period / 4);
    const float row_us = (float)(period - blank) / HALO_PANEL_H;
    const uint32_t scan = te_t + blank;  // the pass after this TE begins
    const bool chase = plan_chase || heavy_req || !fits_ahead(fd, t0 - te_t, blank, row_us, 1.15f);
    const bool light = chase && fits_ahead(fd, 0, blank, row_us, 1.5f);
    frame_seq++;
    int carry = -1;  // the border of the last band split in this frame
    for (int b = 0; b < HALO_BANDS; b++) {
      if (fd[b] < 0) continue;
      const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y), x1 = fd[b], w = x1 + 1;
      const uint32_t c0 = trace_now();
      uint16_t *buf = hd_buffer();
      const uint32_t d0 = trace_now();
      if (cfg.two_cores && w >= 160) {  // wide: in two parts
        const bool fresh = frame_seq - split_seq[b] <= 3;
        const int sx = fresh && split[b] > 32 && split[b] < x1 - 32 ? split[b]
                       : carry >= 0                                 ? constrain(carry, 32, x1 - 32) & ~1
                                                                    : (x1 / 2) & ~1;
        job_buf = buf, job_y = y, job_rows = rows, job_x0 = sx, job_x1 = x1, job_w = w;
        xSemaphoreGive(half_go);
        hb = {buf, y, rows, 0, sx - 1, 0, w};
        clear_part();
        m_draw();
        const uint32_t c1 = trace_now();
        trace_span(TR_BAND, d0, b, c1);
        xSemaphoreTake(half_done, portMAX_DELAY);
        const uint32_t c2 = trace_now();
        if (c2 - c1 >= 5) trace_span(TR_WAIT_HALF, c1, b, c2);
        const int left = c1 - d0, right = job_us, tot = left + right;
        const int step = tot > 0 ? constrain((int)((left - right) * (float)w / (2.0f * tot)), -64, 64) : 0;
        split[b] = constrain(sx - step, 32, x1 - 32) & ~1, split_seq[b] = frame_seq, carry = split[b];
      } else {
        hb = {buf, y, rows, 0, x1, 0, w};
        clear_part();
        m_draw();
        trace_span(TR_BAND, d0, b);
      }
      band_cost[b] = band_cost[b] * 0.5f + 0.5f * (float)(trace_now() - c0);
      if (chase) wait_until(scan + (uint32_t)((y + rows) * row_us) + 40);  // the pass that runs is past the band
      hd_send(0, y, w, rows);
      bands++, px += w * rows;
    }
    uint32_t frame_us = 0, missed = 0;
    if (heavy_req) heavy_req = bands ? 0 : heavy_req - 1;
    if (bands) {
      const uint32_t f0 = trace_now();
      hd_wait_idle();
      trace_span(TR_FINISH, f0);
      frame_us = trace_now() - t0;
      missed = (int32_t)(te - plan_te) > 0 ? te - plan_te : 0;
      trace_span(TR_FRAME, t0, min(missed, (uint32_t)255) | (chase ? 256 : 0), t0 + frame_us);
      stats.drawn++, stats.bands += bands, stats.px += px, stats.sum_us += frame_us, stats.missed += missed;
      stats.chased += chase;
      stats.max_us = max(stats.max_us, frame_us);
      last_show = te + chase;
      stats.late += last_show != plan_show;
      roomy = light ? roomy + 1 : 0;
      sticky = chase && roomy < 30;
      still = 0;
    } else if (++still >= 6) {
      sticky = false, roomy = 0;  // (nothing moved for 0.1 s: the way may change unseen)
    }
    hp_frame_end();  // the sketch asked to sleep — here: the frame is on the panel, the bus is free

    const uint32_t p0 = trace_now();
    uint32_t te_now, te_now_t;
    hd_te_snapshot(&te_now, &te_now_t);
    plan_chase = sticky;
    plan_te = te_now != te ? te_now : te_now + 1;
    if ((int32_t)(plan_te + plan_chase - last_show) <= 0) plan_te = last_show + 1 - plan_chase;
    plan_show = plan_te + plan_chase;
    const uint32_t te_per = hd_te_period(), show_prev = show_t;
    show_t = te_per ? te_now_t + (plan_show - te_now) * te_per + hd_te_blank() : p0;
    trace_mark(TR_CLOCK, (uint16_t)constrain((int32_t)(show_t - p0), 0, 65535), plan_chase);
    // The finger: (the average "update → shown" + 8 ms) before the showing — even steps, between two touch reports
    lead_avg += (constrain((int32_t)(show_t - p0), 0, 50000) - lead_avg) * 0.05f;
    hf_finger_t = show_t - (uint32_t)(lead_avg + 8000);
    float dt = constrain((int32_t)(show_t - show_prev) / 1e6f, 0.001f, 0.1f);
    const bool frame_new = !vt_paused || vt_steps > 0;
    if (vt_paused && frame_new) vt_steps = vt_steps - 1, trace_mark(TR_STEP, vt_steps);
    if (vt_paused || vt_fixed) dt = 1.0f / 60;
    if (frame_new) {
      m_clock += (uint32_t)(dt * 1e6f + 0.5f);
      halo_subpixel = false;
      m_update(vt_paused || vt_fixed ? dt : dt * slowmo);
      const uint32_t u = trace_now() - p0;
      trace_span(TR_PREPARE, p0, 0, p0 + u);
      stats.update_us += u, stats.update_max = max(stats.update_max, u);
    }
    // A frame meant to go ahead of the next pass that won't make it: started at once, behind the pass that runs now — the
    // same pass shows it as planned
    if (!plan_chase && plan_te == te_now + 1 && te_per) {
      int16_t dd[HALO_BANDS];
      portENTER_CRITICAL(&dmg_mux);
      memcpy(dd, dmg, sizeof(dd));
      portEXIT_CRITICAL(&dmg_mux);
      bool any = false;
      for (int d : dd) any |= d >= 0;
      const uint32_t bl = hd_te_blank();
      const float rus = (float)(te_per - bl) / HALO_PANEL_H;
      uint32_t te_c, te_c_t;
      hd_te_snapshot(&te_c, &te_c_t);
      if (any && te_c == te_now && (heavy_req || !fits_ahead(dd, 30, bl, rus, 1.15f)) &&
          fits_ahead(dd, (float)(trace_now() - te_c_t) + 50, bl, rus, 1.5f, (float)te_per))
        plan_te = te_now, plan_chase = true;
    }
    if (shot_y >= 0) render_band(shot_buf, shot_y), shot_y = -1;
    if (bench_n > 0) {
      const uint32_t b0 = trace_now();
      for (int y = 0; y < HALO_H; y += HALO_ROWS) render_band(shot_buf, y);
      LOG("bench: a full frame by one core %.2f ms\n", (trace_now() - b0) / 1000.0f);
      bench_n = bench_n - 1;
    }
    if (cfg.report_ms && (int32_t)(millis() - report_at) >= 0) {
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

// ---------- Commands ----------
// shot: there is no room for the whole picture (330 KB) — a band at a time, the animations stopped meanwhile. The format
// is tools/screenshot.py's, as every board's
static void cmd_shot(const char *) {
  uint16_t *b = (uint16_t *)malloc(HALO_ROWS * HALO_W * 2);
  if (!b) return (void)LOG("shot: no memory\n");
  const bool was = vt_paused;
  vt_paused = true;
  delay(40);
  shot_buf = b;
  uint32_t sum = 0;
  halo_serial_binary(true);
  Serial.printf("SHOT %d %d\n", HALO_W, HALO_H);
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {
    shot_y = y;
    for (const uint32_t t0 = millis(); shot_y >= 0 && millis() - t0 < 500;) delay(1);
    if (shot_y >= 0) {  // (no frames: taken back before the band is given back — this task and the frames' share a core, so
      shot_y = -1;      // it is not being drawn now)
      break;
    }
    const int n = min(HALO_ROWS, HALO_H - y) * HALO_W;
    for (int i = 0; i < n; i++) b[i] = __builtin_bswap16(b[i]), sum += b[i];
    if (!hc_serial_all((const uint8_t *)b, n * 2)) break;  // (nobody reads)
  }
  Serial.printf("\nSHOT END %lu\n", (unsigned long)sum);
  halo_serial_binary(false);
  vt_paused = was;
  free(b);
}

static void cmd_bench(const char *a) {
  uint16_t *b = (uint16_t *)malloc(HALO_ROWS * HALO_W * 2);
  if (!b) return;
  shot_buf = b, bench_n = constrain(atoi(a), 1, 20);
  for (const uint32_t t0 = millis(); bench_n > 0 && millis() - t0 < 5000;) delay(5);
  bench_n = 0;  // (as in shot)
  free(b);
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

// BOOT: a press counts when it is down two looks in a row after two up; held longer than HALO_BOOT_LONG_MS — a long one too
static bool boot_swallow;  // BOOT woke the board: that press is counted already
static bool boot_down, boot_long_done = true;
static uint32_t boot_down_ms;

void hf_swallow_boot() {
  boot_swallow = true;
}
bool halo_boot_click() {
  static uint8_t hist = 0xFF, turn;
  if (boot_cmd) return boot_cmd = false, true;
  if (boot_swallow) boot_swallow = false, boot_down = true, boot_down_ms = millis(), boot_long_done = false;
  if (++turn & 1) return false;  // (every other frame: a look stops the flash for a few µs)
  hp_boot_poll();
  hist = hist << 1 | !hp_boot_down();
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
  m_update = update, m_draw = draw;
  hc_begin(cfg.name);
  if (hc_safe_mode()) return false;
  if (!hd_begin(cfg.buffers, cfg.brightness)) return hc_no_frames(), false;
  hc_stage(4);
  if (cfg.touch) ht_begin();
  hr_begin();
  hp_begin();
  ha_begin();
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
  halo_trace_name(TR_STEP, "step", 'i');
  halo_trace_name(TR_CLOCK, "clock", 'i');
  halo_command("shot", cmd_shot);
  halo_command("bench", cmd_bench);
  halo_command("pause", [](const char *) { vt_steps = 0, vt_paused = true; });
  halo_command("resume", [](const char *) { vt_steps = 0, vt_paused = false; });
  halo_command("step", [](const char *a) { vt_steps = vt_steps + max(1, atoi(a)), vt_paused = true; });
  halo_command("lcdcmd", [](const char *a) {  // (debug) lcdcmd C [D] — a panel command, hex
    unsigned c = 0, d = 0;
    const int n = sscanf(a, "%x %x", &c, &d);
    if (n < 1) return;
    raw_req = (int)(c << 9 | (n == 2 ? 0x100 | (d & 0xFF) : 0));
    LOG("lcdcmd 0x%02x%s\n", c, n == 2 ? " + data" : "");
  });
  halo_command("clock", [](const char *a) { vt_fixed = !strcmp(a, "fixed"); });
  halo_command("slow", [](const char *a) { slowmo = 1 / constrain((float)atof(a), 1.0f, 100.0f); });
  halo_command("bright", [](const char *a) { halo_brightness(atoi(a)); });
  halo_command("boot", [](const char *a) { (strstr(a, "long") ? boot_long_cmd : boot_cmd) = true; });
  halo_command("redraw", [](const char *) { halo_damage_all(); });
  halo_command("prof", [](const char *) { hp_on = !hp_on; });
  if (cfg.two_cores) xTaskCreatePinnedToCore(helper_task, "helper", 5120, nullptr, 10, nullptr, 0);
  xTaskCreatePinnedToCore(frame_task, "frames", 8192, nullptr, 5, nullptr, 1);
  LOG("halo: started, %u KB of memory free\n", (unsigned)(heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024));
  return true;
}

void halo_loop() {
  hc_loop();
  hp_loop();
  hr_tick();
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
    if (hp_on && s.drawn) {  // ms a drawn frame: core 1 / core 0
      static const char *const N[HP_PARTS] = {"text", "mask", "image", "rrect", "circle", "ring", "arc", "edge", "pixels", "clear", "-"};
      const float k = 1000.0f / clock_get_hz(clk_sys) / s.drawn;
      char line[180];
      for (int half = 0; half < 2; half++) {
        int n = snprintf(line, sizeof(line), "%s prof ms/frame (core1/core0):", cfg.name);
        for (int i = half ? 6 : 0; i < (half ? HP_PARTS - 1 : 6); i++)
          n += snprintf(line + n, sizeof(line) - n, " %s %.2f/%.2f", N[i], hp_report[1][i] * k, hp_report[0][i] * k);
        LOG("%s\n", line);
      }
    }
    report_ready = false;
  }
  delay(5);
}

#endif  // HALO_BOARD_RP2350_AMOLED18
