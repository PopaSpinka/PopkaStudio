// One drawing task, logical row bands and the display's 60 Hz timer.
// No full-screen buffer, helper core, scan chasing or PSRAM-only diagnostics.
#include <sdkconfig.h>
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"
#include "halo_spans.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

HALO_TLS HaloBand hb;
uint32_t hf_finger_t;

static HaloUpdate update_frame;
static HaloDraw draw_frame;
static HaloSpans damage[HALO_BANDS];
static portMUX_TYPE damage_mux = portMUX_INITIALIZER_UNLOCKED;
static bool started;
static uint64_t frame_clock;
static volatile int brightness_req = -1, power_req = -1;
static volatile bool display_on = true;

void halo_damage(int x0, int y0, int x1, int y1) {
  x0 = max(x0, 0), y0 = max(y0, 0);
  x1 = min(x1, HALO_W - 1), y1 = min(y1, HALO_H - 1);
  if (x0 > x1 || y0 > y1) return;
  portENTER_CRITICAL(&damage_mux);
  for (int b = y0 / HALO_ROWS; b <= y1 / HALO_ROWS; b++) halo_spans_add(damage[b], x0, x1);
  portEXIT_CRITICAL(&damage_mux);
}

void halo_damage_f(float x0, float y0, float x1, float y1) {
  halo_damage(halo_floor(x0) - 1, halo_floor(y0) - 1, halo_floor(x1) + 2, halo_floor(y1) + 2);
}

void halo_damage_all() {
  halo_damage(0, 0, HALO_W - 1, HALO_H - 1);
}

uint32_t halo_us() { return (uint32_t)frame_clock; }
uint32_t halo_ms() { return (uint32_t)(frame_clock / 1000); }

// The frame timer has no panel scan to chase: every changed band goes out at once.
void halo_heavy() {}
void halo_brightness(uint8_t level) { brightness_req = level; }
void halo_display_on(bool on) { display_on = on, power_req = on; }
bool halo_display_is_on() { return display_on; }

static void frame_task(void *) {
  uint32_t next_tick = hd_te_count() + 1, previous = 0;
  bool first = true;
  halo_damage_all();
  for (;;) {
    if (!hd_wait_te(next_tick, 50)) {
      vTaskDelay(1);
      continue;
    }
    // Always choose the next tick after the work, rather than catch up missed frames.
    const uint32_t now = (uint32_t)esp_timer_get_time();
    const uint32_t elapsed = previous ? constrain(now - previous, 1000u, 100000u) : 16667u;
    previous = now;
    if (first) hc_stage(6), first = false;
    if (brightness_req >= 0) {
      const int level = brightness_req;
      brightness_req = -1;
      hd_set_brightness(level);
    }
    if (power_req >= 0) {
      const int on = power_req;
      power_req = -1;
      hd_set_power(on);
    }
    frame_clock += elapsed;
    hf_finger_t = now - 8000;
    halo_subpixel = false;
    update_frame(elapsed * 0.000001f);

    HaloSpans pending[HALO_BANDS];
    portENTER_CRITICAL(&damage_mux);
    memcpy(pending, damage, sizeof(pending));
    for (auto &d : damage) d.n = 0;
    portEXIT_CRITICAL(&damage_mux);
    for (int b = 0; b < HALO_BANDS; b++) {
      HaloSpans &d = pending[b];
      halo_spans_sort(d);
      const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y);
      for (int i = 0; i < d.n; i++) {
        // CO5300 windows cover pairs of pixels. Both screen dimensions are even,
        // including the final short band (6 portrait / 10 landscape rows).
        const int x0 = d.x0[i] & ~1, x1 = min((int)d.x1[i] | 1, HALO_W - 1);
        const int w = x1 - x0 + 1;
        uint16_t *buf = hd_buffer();
        hb = {buf, y, rows, x0, x1, x0, w};
        memset(buf, 0, w * rows * sizeof(uint16_t));
        draw_frame();
        hd_send(x0, y, w, rows);
      }
    }
    hd_wait_idle();
    hp_frame_end();  // sleep/power requests only after the last DMA has finished
    halo_trace_pump();
    next_tick = hd_te_count() + 1;
  }
}

bool halo_begin(HaloUpdate update, HaloDraw draw, const HaloConfig &cfg) {
  if (started) return false;
  hc_begin(cfg.name);
  if (hc_safe_mode() || !update || !draw) return hc_boot_done(), false;
  if (!hd_begin(cfg.bus_hz, cfg.buffers, cfg.brightness)) return hc_boot_done(), false;
  hc_stage(4);
  hs_begin(cfg.touch);
  hr_begin();
  hu_begin();
  update_frame = update;
  draw_frame = draw;
  hc_stage(5);
  const BaseType_t ok = xTaskCreate(frame_task, "halo_frames", 6144, nullptr, 5, nullptr);
  hc_boot_done();
  if (ok != pdPASS) {
    LOG("halo: no memory for frame task\n");
    return false;
  }
  started = true;
  return true;
}

void halo_loop() {
  hc_loop();
  if (started) hr_tick();
  delay(5);
}
#endif
