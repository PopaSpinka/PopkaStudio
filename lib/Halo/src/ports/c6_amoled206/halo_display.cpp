// Waveshare ESP32-C6-Touch-AMOLED-2.06: CO5300, SPI2 QSPI, internal RAM only.
// The panel stays in its native 410 x 502 orientation. Transform small changed bands,
// not a framebuffer; the frame clock is a timer, not the panel's TE signal.
#include <sdkconfig.h>
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_lcd_io_spi.h>
#include <esp_lcd_panel_io.h>

static_assert(HALO_ROWS == 16, "C6 AMOLED uses 16-row bands");
static constexpr int PIN_SCLK = 0, PIN_D0 = 1, PIN_D1 = 2, PIN_D2 = 3, PIN_D3 = 4;
static constexpr int PIN_CS = 5, PIN_RESET = 11, X_OFFSET = 22;
static constexpr uint32_t SPI_HZ = 40000000;
static constexpr int MAX_PX = HALO_W * HALO_ROWS, MAX_BUFS = 2;

static esp_lcd_panel_io_handle_t io;
static bool bus_open, ready;
static uint16_t *bufs[MAX_BUFS];
#ifdef HALO_LANDSCAPE
static uint16_t *spare;
#endif
static int nbufs, next_buf;
static bool reserved;
static SemaphoreHandle_t free_sem;
static volatile esp_err_t fault = ESP_OK;

static bool checked(esp_err_t err, const char *what) {
  if (err == ESP_OK) return true;
  fault = err;
  LOG("display: %s failed: %s\n", what, esp_err_to_name(err));
  return false;
}

static bool IRAM_ATTR on_sent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t woken = pdFALSE;
  if (xSemaphoreGiveFromISR(free_sem, &woken) != pdTRUE) fault = ESP_FAIL;
  return woken == pdTRUE;
}

// Commands: single line, 0x02 + 00 <register> 00; pixels: quad, 0x32 + 00 3C 00.
// esp_lcd serializes parameter transfers after pending color transfers.
static bool cmd(uint8_t reg, const void *data = nullptr, size_t bytes = 0) {
  return io && checked(esp_lcd_panel_io_tx_param(io, 0x02000000 | (uint32_t)reg << 8, data, bytes), "command");
}

static bool reg8(uint8_t reg, uint8_t value) {
  return cmd(reg, &value, 1);
}

// Logical rectangle -> native rectangle, with NO controller column offset.
static void native_window(int x, int y, int w, int rows, int *c, int *r, int *nw, int *nh) {
#ifdef HALO_LANDSCAPE
#ifdef HALO_FLIP
  *c = y, *r = 502 - x - w;
#else
  *c = 410 - y - rows, *r = x;
#endif
  *nw = rows, *nh = w;
#else
#ifdef HALO_FLIP
  *c = 410 - x - w, *r = 502 - y - rows;
#else
  *c = x, *r = y;
#endif
  *nw = w, *nh = rows;
#endif
}

// Packed row-major pixels, already in Halo's wire byte order. Never swap bytes.
// Use the actual rows, not HALO_ROWS: the last band is only 6 or 10 rows high.
static void turn_band(const uint16_t *src, uint16_t *dst, int w, int rows) {
#ifdef HALO_LANDSCAPE
  for (int k = 0; k < rows; k++)
    for (int j = 0; j < w; j++) {
#ifdef HALO_FLIP
      dst[(w - 1 - j) * rows + k] = src[k * w + j];
#else
      dst[j * rows + rows - 1 - k] = src[k * w + j];
#endif
    }
#elif defined(HALO_FLIP)
  const int n = w * rows;
  if (src == dst) {
    for (int i = 0; i < n / 2; i++) {
      const uint16_t t = dst[i];
      dst[i] = dst[n - 1 - i], dst[n - 1 - i] = t;
    }
  } else {
    for (int i = 0; i < n; i++) dst[n - 1 - i] = src[i];
  }
#else
  for (int i = 0; i < w * rows; i++) dst[i] = src[i];
#endif
}

uint16_t *hd_buffer() {
  if (!free_sem || !nbufs) return nullptr;
  if (!reserved) {
    const uint32_t t0 = trace_now();
    if (xSemaphoreTake(free_sem, portMAX_DELAY) != pdTRUE) {
      checked(ESP_FAIL, "buffer semaphore");
      return nullptr;
    }
    if (trace_now() - t0 >= 5) trace_span(TR_BLIT_WAIT, t0);
    reserved = true;
  }
  return bufs[next_buf];
}

static void return_buffer() {
  if (xSemaphoreGive(free_sem) != pdTRUE) checked(ESP_FAIL, "return buffer");
}

void hd_send(int x, int y, int w, int rows) {
  if (!reserved) return;
  reserved = false;
  // All four native windows must start even and end odd (CO5300 requirement).
  if (fault != ESP_OK || x < 0 || y < 0 || w <= 0 || rows <= 0 || rows > HALO_ROWS ||
      x > HALO_W - w || y > HALO_H - rows || ((x | y | w | rows) & 1)) {
    if (fault == ESP_OK) checked(ESP_ERR_INVALID_ARG, "band geometry");
    return_buffer();
    return;
  }
  int c, r, nw, nh;
  native_window(x, y, w, rows, &c, &r, &nw, &nh);
  const int c0 = c + X_OFFSET, c1 = c0 + nw - 1, r1 = r + nh - 1;
  const uint8_t ca[4] = {(uint8_t)(c0 >> 8), (uint8_t)c0, (uint8_t)(c1 >> 8), (uint8_t)c1};
  const uint8_t ra[4] = {(uint8_t)(r >> 8), (uint8_t)r, (uint8_t)(r1 >> 8), (uint8_t)r1};
  // Every band gets an exact native window: a rotated next band is not below this one.
  if (!cmd(0x2A, ca, sizeof(ca)) || !cmd(0x2B, ra, sizeof(ra)) || !cmd(0x2C)) {
    return_buffer();
    return;
  }
#ifdef HALO_LANDSCAPE
  turn_band(bufs[next_buf], spare, w, rows);
  uint16_t *drawn = bufs[next_buf];
  bufs[next_buf] = spare, spare = drawn;
#else
  turn_band(bufs[next_buf], bufs[next_buf], w, rows);
#endif
  if (!checked(esp_lcd_panel_io_tx_color(io, 0x32003C00, bufs[next_buf], w * rows * 2), "pixels")) {
    // A rejected transaction has no callback: return its reservation ourselves.
    return_buffer();
    return;
  }
  next_buf = (next_buf + 1) % nbufs;
}

void hd_wait_idle() {
  if (!free_sem) return;
  // No buffer is held by the caller between frames; drain and restore all tokens.
  const int count = nbufs - (reserved ? 1 : 0);
  int taken = 0;
  for (; taken < count; taken++)
    if (xSemaphoreTake(free_sem, portMAX_DELAY) != pdTRUE) {
      checked(ESP_FAIL, "idle semaphore");
      break;
    }
  while (taken-- > 0) return_buffer();
}

void hd_set_brightness(uint8_t level) {
  if (ready && fault == ESP_OK) reg8(0x51, level);
}

void hd_set_power(bool on) {
  // Display Off retains GRAM; no CPU sleep or PMIC settings are changed here.
  if (ready && fault == ESP_OK) cmd(on ? 0x29 : 0x28);
}

int hd_buffers() {
  return nbufs;
}

void hd_state(int *fly, int *queued, int *free_bufs) {
  const int fr = free_sem ? (int)uxSemaphoreGetCount(free_sem) : -1;
  *fly = fr >= 0 && fr + (reserved ? 1 : 0) < nbufs ? 0 : -1;
  *queued = fr >= 0 ? nbufs - fr - (reserved ? 1 : 0) : 0;
  *free_bufs = fr;
}

// ---------- 60 Hz frame clock (not a panel scan/TE measurement) ----------
static volatile uint32_t te_rise, te_period, te_count;
static TaskHandle_t te_waiter;
static portMUX_TYPE te_mux = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t te_timer;
static bool timer_running;

static void te_tick(void *) {
  const uint32_t now = (uint32_t)esp_timer_get_time();
  portENTER_CRITICAL(&te_mux);
  if (te_rise && now - te_rise < 25000) te_period = now - te_rise;
  te_rise = now;
  te_count = te_count + 1;
  TaskHandle_t waiter = te_waiter;
  portEXIT_CRITICAL(&te_mux);
  if (halo_trace_on) halo_trace_put(TR_TE, now, 0, 0);
  if (waiter) xTaskNotifyGive(waiter);
}

bool hd_wait_te(uint32_t count, uint32_t timeout_ms) {
  if (!timer_running) return false;
  const TickType_t start = xTaskGetTickCount(), timeout = pdMS_TO_TICKS(timeout_ms);
  portENTER_CRITICAL(&te_mux);
  te_waiter = xTaskGetCurrentTaskHandle();
  portEXIT_CRITICAL(&te_mux);
  ulTaskNotifyTake(pdTRUE, 0);
  // A single deadline: intervening notifications must not renew the timeout.
  while ((int32_t)(hd_te_count() - count) < 0) {
    const TickType_t elapsed = xTaskGetTickCount() - start;
    if (elapsed >= timeout) break;
    ulTaskNotifyTake(pdTRUE, timeout - elapsed);
  }
  portENTER_CRITICAL(&te_mux);
  te_waiter = nullptr;
  const bool reached = (int32_t)(te_count - count) >= 0;
  portEXIT_CRITICAL(&te_mux);
  return reached;
}

void hd_te_snapshot(uint32_t *count, uint32_t *rise) {
  portENTER_CRITICAL(&te_mux);
  *count = te_count, *rise = te_rise;
  portEXIT_CRITICAL(&te_mux);
}

uint32_t hd_te_count() {
  return te_count;
}
uint32_t hd_te_period() {
  return (uint32_t)esp_timer_get_time() - te_rise < 100000 ? te_period : 0;
}
uint32_t hd_te_rise() {
  return te_rise;
}
uint32_t hd_te_blank() {
  return 0;
}

void hd_regs(char *out, int n) {
  if (n > 0) snprintf(out, n, "QSPI 40 MHz, CO5300 offset 22, 60 Hz timer (not TE), error %d", (int)fault);
}

static void cleanup() {
  ready = false;
  if (timer_running) {
    if (!checked(esp_timer_stop(te_timer), "timer stop")) return;
    timer_running = false;
  }
  if (te_timer) {
    if (!checked(esp_timer_delete(te_timer), "timer delete")) return;
    te_timer = nullptr;
  }
  // Deleting IO drains queued transfers: keep callback semaphore and DMA memory alive until then.
  if (io) {
    if (!checked(esp_lcd_panel_io_del(io), "IO delete")) return;
    io = nullptr;
  }
  if (bus_open) {
    if (!checked(spi_bus_free(SPI2_HOST), "bus free")) return;
    bus_open = false;
  }
  if (free_sem) vSemaphoreDelete(free_sem), free_sem = nullptr;
  for (auto &b : bufs) {
    heap_caps_free(b);
    b = nullptr;
  }
#ifdef HALO_LANDSCAPE
  heap_caps_free(spare);
  spare = nullptr;
#endif
  nbufs = next_buf = 0;
  reserved = false;
}

static bool start(uint8_t brightness) {
  hc_stage(1);
  spi_bus_config_t bus = {};
  bus.sclk_io_num = PIN_SCLK;
  bus.mosi_io_num = PIN_D0;
  bus.miso_io_num = PIN_D1;
  bus.quadwp_io_num = PIN_D2;
  bus.quadhd_io_num = PIN_D3;
  bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
  bus.max_transfer_sz = MAX_PX * 2;
  bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  if (!checked(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), "SPI init")) return false;
  bus_open = true;

  // Two queued bands maximum, irrespective of the S3-oriented requested pool size.
  // Portrait: 26,240 bytes; landscape: 48,192 bytes including the rotation spare.
  nbufs = MAX_BUFS;
  free_sem = xSemaphoreCreateCounting(nbufs, nbufs);
  if (!free_sem) return checked(ESP_ERR_NO_MEM, "semaphore allocation");
  for (int i = 0; i < nbufs; i++) {
    bufs[i] = (uint16_t *)heap_caps_aligned_alloc(4, MAX_PX * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!bufs[i]) return checked(ESP_ERR_NO_MEM, "DMA allocation");
  }
#ifdef HALO_LANDSCAPE
  spare = (uint16_t *)heap_caps_aligned_alloc(4, MAX_PX * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!spare) return checked(ESP_ERR_NO_MEM, "rotation allocation");
#endif
  esp_lcd_panel_io_spi_config_t config = {};
  config.cs_gpio_num = PIN_CS;
  config.dc_gpio_num = -1;
  config.pclk_hz = SPI_HZ;
  config.trans_queue_depth = MAX_BUFS;
  config.on_color_trans_done = on_sent;
  config.lcd_cmd_bits = 32;
  config.lcd_param_bits = 8;
  config.flags.quad_mode = 1;
  if (!checked(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &config, &io), "panel IO")) return false;

  hc_stage(2);
  if (!checked(gpio_set_direction((gpio_num_t)PIN_RESET, GPIO_MODE_OUTPUT), "reset direction") ||
      !checked(gpio_set_level((gpio_num_t)PIN_RESET, 1), "reset high")) return false;
  delay(10);
  if (!checked(gpio_set_level((gpio_num_t)PIN_RESET, 0), "reset low")) return false;
  delay(120);
  if (!checked(gpio_set_level((gpio_num_t)PIN_RESET, 1), "reset release")) return false;
  delay(120);
  if (!cmd(0x11)) return false;
  delay(120);
  if (!reg8(0xFE, 0x00) || !reg8(0xC4, 0x80) || !reg8(0x3A, 0x55) || !reg8(0x53, 0x20) ||
      !reg8(0x63, 0xFF) || !reg8(0x36, 0x00) || !cmd(0x20) || !cmd(0x38) ||
      !reg8(0x51, 0) || !reg8(0x58, 0x00)) return false;

  hc_stage(3);
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {
    uint16_t *b = hd_buffer();
    if (!b) return false;
    memset(b, 0, MAX_PX * 2);
    hd_send(0, y, HALO_W, min(HALO_ROWS, HALO_H - y));
    if (fault != ESP_OK) return false;
  }
  hd_wait_idle();
  if (fault != ESP_OK || !cmd(0x29) || !reg8(0x51, brightness)) return false;
  const esp_timer_create_args_t args = {te_tick, nullptr, ESP_TIMER_TASK, "halo_te", true};
  if (!checked(esp_timer_create(&args, &te_timer), "timer create") ||
      !checked(esp_timer_start_periodic(te_timer, 16667), "timer start")) return false;
  timer_running = true;
  return true;
}

bool hd_begin(uint32_t, int, uint8_t brightness) {
  if (ready) return fault == ESP_OK;
  // Do not overwrite resources if a preceding failed cleanup could not release them.
  if (io || bus_open || free_sem || te_timer) return false;
  fault = ESP_OK;
  if (!start(brightness)) {
    if (io) cmd(0x28);  // best effort: a failed initialization must not leave a lit, undefined screen
    cleanup();
    return false;
  }
  ready = true;
  LOG("display: CO5300 %dx%d, QSPI 40 MHz, %d DMA bands, 60 Hz timer\n", HALO_W, HALO_H, nbufs);
  return true;
}
#endif  // HALO_BOARD_C6AMOLED206
