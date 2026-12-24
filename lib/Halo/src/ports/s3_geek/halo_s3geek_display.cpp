// The Waveshare ESP32-S3-GEEK display for Halo: an ST7789 (1.14″, 240 × 135 of its 240 × 320 RAM) on SPI2, write only.
//
// The panel has its own memory, as on the C6-LCD-1.47 and WT32-SC01 Plus: a frame is the bands that changed, each
// drawn into a small DMA buffer in internal memory and written into its window. No frame buffer is kept on our side.
//
// The bus is ESP-IDF's esp_lcd "spi" panel IO on SPI2 (matching ports/c6_lcd147/halo_c6_display.cpp):
//   * pixels — esp_lcd_panel_io_tx_color: queued, does not wait; "sent" comes as a callback from the interrupt and frees
//     the band's buffer (a counting semaphore);
//   * a window — CASET (0x2A), RASET (0x2B), then the pixels after RAMWR (0x2C). The window runs to the bottom of the
//     screen: the next band right under this one with the same columns goes after RAMWRC (0x3C, "write on") with no
//     window commands. A command waits until the queued pixels are out (the driver's rule).
//
// Which way up: MADCTL. The default is wide (240 × 135, 0x70 — Waveshare's landscape orientation); tall (HALO_PORTRAIT)
// uses 0x00. Offsets match the 1.14″ glass centered inside the ST7789's 240 × 320 RAM (40, 52/53).
//
// No TE line on this board: a 60 Hz timer gives the frames their step (a moving edge can show a tear).
// Brightness: the backlight's PWM (GPIO 7, through an SS8050 transistor), 13 bits at 4.8 kHz with a cubic curve
// (matching ports/s3_amoled175/halo_display_st7789.cpp).
//
// Bring-up serial commands:
//   lcd madctl HEX | lcd inv 0|1 | lcd off X Y | lcd test | lcd mhz N (5..80)
#include <sdkconfig.h>
#if defined(HALO_BOARD_S3GEEK)  // this board's port: other boards build their own
#include "halo_s3geek.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_lcd_io_spi.h>
#include <esp_lcd_panel_io.h>

#define MAX_PX (HALO_ROWS * HALO_W)
#define MAX_BUFS 4

// MADCTL: MY 0x80, MX 0x40, MV 0x20 (rows and columns swapped), ML 0x10; RGB order (bit 3 clear)
#ifndef HALO_S3GEEK_MADCTL
#ifdef HALO_PORTRAIT
#define HALO_S3GEEK_MADCTL 0x00
#else
#define HALO_S3GEEK_MADCTL 0x70
#endif
#endif

static esp_lcd_panel_io_handle_t io;
static uint16_t *bufs[MAX_BUFS];
static int nbufs, next_buf;
static SemaphoreHandle_t free_sem;
static int last_x = -1, last_w, last_y;  // the last band's window
static volatile int madctl_req = -1, invert_req = -1, hz_req = -1;
static volatile int off_req = 0, off_x_req = 0, off_y_req = 0;
static volatile bool test_req;
static int off_x_ovr = -1, off_y_ovr = -1;  // manual window offset override from "lcd off X Y" (-1: auto)
static uint32_t spi_hz = HALO_S3GEEK_SPI_HZ;
static uint8_t madctl = HALO_S3GEEK_MADCTL;

static bool IRAM_ATTR on_sent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(free_sem, &woken);
  return woken == pdTRUE;
}

static void take_free() {
  xSemaphoreTake(free_sem, portMAX_DELAY);
}

uint16_t *hd_buffer() {
  if (uxSemaphoreGetCount(free_sem) == 0) {
    const uint32_t t0 = trace_now();
    take_free();
    trace_span(TR_BLIT_WAIT, t0);
  } else {
    xSemaphoreTake(free_sem, 0);
  }
  return bufs[next_buf];
}

// Two at once — the next one and the one after (two pieces of one band, drawn by both cores): two hd_send in order
void hd_buffer2(uint16_t **a, uint16_t **b) {
  *a = hd_buffer();
  const uint32_t t0 = trace_now();
  take_free();
  if (trace_now() - t0 >= 5) trace_span(TR_BLIT_WAIT, t0);
  *b = bufs[(next_buf + 1) % nbufs];
}

// The panel's window for our rectangle: the 1.14″ 135 × 240 glass sits inside the ST7789's 240 × 320 memory
static void window_offsets(int &ox, int &oy) {
  if (off_x_ovr >= 0 && off_y_ovr >= 0) {
    ox = off_x_ovr, oy = off_y_ovr;
    return;
  }
  if (madctl & 0x20) {
    ox = 40;
    oy = (madctl & 0x80) ? 52 : 53;
  } else {
    ox = (madctl & 0x40) ? 53 : 52;
    oy = 40;
  }
}

static void window(int x0, int y0, int x1, int y1) {
  int ox = 0, oy = 0;
  window_offsets(ox, oy);
  x0 += ox, x1 += ox, y0 += oy, y1 += oy;
  const uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
  const uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
  esp_lcd_panel_io_tx_param(io, 0x2A, ca, 4);
  esp_lcd_panel_io_tx_param(io, 0x2B, ra, 4);
}

void hd_send(int x0, int y, int w, int rows) {
  const bool cont = x0 == last_x && w == last_w && y == last_y;
  last_x = x0, last_w = w, last_y = y + rows;
  if (!cont) window(x0, y, x0 + w - 1, HALO_H - 1);  // the window — to the bottom of the screen
  esp_lcd_panel_io_tx_color(io, cont ? 0x3C : 0x2C, bufs[next_buf], w * rows * 2);
  next_buf = (next_buf + 1) % nbufs;
}

// lcd test: 2 px lines along the edges, straight into the panel after a frame — top red, bottom green, left blue, right
// white. A wrong offset hides one of them past the glass; wrong colours or a mirrored picture show at once.
static void test_rect(int x, int y, int w, int h, uint16_t rgb565) {
  for (int i = 0; i < nbufs; i++) take_free();  // nothing on the bus
  uint16_t *b = bufs[0];
  for (int i = 0; i < w * h; i++) b[i] = HALO_PX(rgb565);
  window(x, y, x + w - 1, y + h - 1);
  esp_lcd_panel_io_tx_color(io, 0x2C, b, w * h * 2);
  take_free();  // sent: the callback gave one back
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
}

static void test_pattern() {
  test_rect(0, 0, HALO_W, 2, 0xF800);
  test_rect(0, HALO_H - 2, HALO_W, 2, 0x07E0);
  test_rect(0, 0, 2, HALO_H, 0x001F);
  test_rect(HALO_W - 2, 0, 2, HALO_H, 0xFFFF);
}

static bool io_open(uint32_t hz);

void hd_wait_idle() {
  for (int i = 0; i < nbufs; i++) take_free();
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
  last_x = -1;  // the next frame's first band — always with its window
  // The bus is free here: apply what the lcd command asked for
  bool again = false;
  if (madctl_req >= 0) {
    madctl = madctl_req, madctl_req = -1, again = true;
    esp_lcd_panel_io_tx_param(io, 0x36, &madctl, 1);
  }
  if (off_req) {
    off_req = 0, off_x_ovr = off_x_req, off_y_ovr = off_y_req, again = true;
    LOG("display: offset %d %d\n", off_x_ovr, off_y_ovr);
  }
  if (invert_req >= 0) esp_lcd_panel_io_tx_param(io, invert_req ? 0x21 : 0x20, nullptr, 0), invert_req = -1;
  if (hz_req > 0) {  // (another clock: reopen the port — the bus is free here)
    esp_lcd_panel_io_del(io), io = nullptr;
    if (!io_open(hz_req)) io_open(spi_hz);
    else spi_hz = hz_req;
    hz_req = -1, again = true;
    LOG("display: SPI %.1f MHz\n", spi_hz / 1e6f);
  }
  if (again) halo_damage_all();
  if (test_req) test_req = false, test_pattern();
}

// Backlight: 13 bits at 4.8 kHz on a cubic curve (matching halo_display_st7789.cpp — smooth low-end dimming)
#define BL_BITS 13
#define BL_HZ 4800
#define BL_MAX ((1 << BL_BITS) - 1)
static uint8_t bl_level = 180;
static uint32_t bl_duty(uint8_t level) {
  return level ? max(1, (int)((uint64_t)level * level * level * BL_MAX / 16581375)) : 0;
}

void hd_set_brightness(uint8_t level) {
  bl_level = level;
  ledcWrite(HALO_PIN_LCD_BL, bl_duty(level));
}

void hd_set_power(bool on) {  // the picture stays in the panel's memory; only the light goes
  ledcWrite(HALO_PIN_LCD_BL, on ? bl_duty(bl_level) : 0);
}

int hd_buffers() {
  return nbufs;
}

void hd_state(int *f, int *queued, int *free_bufs) {
  const int fr = free_sem ? (int)uxSemaphoreGetCount(free_sem) : -1;
  *f = fr >= 0 && fr < nbufs ? 0 : -1, *queued = fr >= 0 ? nbufs - fr : 0, *free_bufs = fr;
}

// ---------- The frame clock: a 60 Hz timer in place of TE ----------
static volatile uint32_t te_rise, te_period, te_count;
static volatile TaskHandle_t te_waiter;
static portMUX_TYPE te_mux = portMUX_INITIALIZER_UNLOCKED;  // the tick's number and its time — as a pair
static esp_timer_handle_t te_timer;

static void te_tick(void *) {  // the timer's task, 60 times a second
  const uint32_t now = (uint32_t)esp_timer_get_time();
  portENTER_CRITICAL(&te_mux);
  if (te_rise && now - te_rise < 25000) te_period = now - te_rise;
  te_rise = now;
  te_count = te_count + 1;
  portEXIT_CRITICAL(&te_mux);
  if (halo_trace_on) halo_trace_put(TR_TE, now, 0, 0);
  TaskHandle_t w = te_waiter;
  if (w) xTaskNotifyGive(w);
}

bool hd_wait_te(uint32_t count, uint32_t timeout_ms) {
  te_waiter = xTaskGetCurrentTaskHandle();
  ulTaskNotifyTake(pdTRUE, 0);  // old notifications do not count — the counter does
  bool ok = true;
  while (ok && (int32_t)(te_count - count) < 0) ok = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(timeout_ms)) > 0;
  te_waiter = nullptr;
  return ok;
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
  return 0;  // (no panel pass to keep up with: the frame's time is the tick's)
}

void hd_regs(char *out, int n) {
  int ox = 0, oy = 0;
  window_offsets(ox, oy);
  snprintf(out, n, "spi %.1f MHz, madctl %02x, off %d,%d, ticks from the timer", spi_hz / 1e6f, madctl, ox, oy);
}

// ---------- Start ----------
static bool io_open(uint32_t hz) {
  esp_lcd_panel_io_spi_config_t ic = {};
  ic.cs_gpio_num = HALO_PIN_LCD_CS;
  ic.dc_gpio_num = HALO_PIN_LCD_DC;
  ic.spi_mode = 0;
  ic.pclk_hz = hz;
  ic.trans_queue_depth = MAX_BUFS + 2;
  ic.on_color_trans_done = on_sent;
  ic.lcd_cmd_bits = 8;
  ic.lcd_param_bits = 8;
  return esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ic, &io) == ESP_OK;
}

static void cmd(uint8_t c, std::initializer_list<uint8_t> data = {}) {
  esp_lcd_panel_io_tx_param(io, c, data.size() ? data.begin() : nullptr, data.size());
}

bool hd_begin(uint32_t, int buffers, uint8_t brightness) {
  // Keep backlight off until the panel memory is cleared to black
  ledcAttach(HALO_PIN_LCD_BL, BL_HZ, BL_BITS);
  ledcWrite(HALO_PIN_LCD_BL, 0);
  bl_level = brightness;

  hc_stage(1);
  spi_bus_config_t bc = {};
  bc.mosi_io_num = HALO_PIN_LCD_MOSI;
  bc.sclk_io_num = HALO_PIN_LCD_SCLK;
  bc.miso_io_num = -1;
  bc.quadwp_io_num = -1;
  bc.quadhd_io_num = -1;
  bc.max_transfer_sz = MAX_PX * 2;
  if (spi_bus_initialize(SPI2_HOST, &bc, SPI_DMA_CH_AUTO) != ESP_OK) {
    LOG("display: the SPI bus did not start\n");
    return false;
  }
  if (!io_open(spi_hz)) {
    LOG("display: the panel's port did not start\n");
    return false;
  }

  hc_stage(2);
  gpio_set_direction((gpio_num_t)HALO_PIN_LCD_RST, GPIO_MODE_OUTPUT);
  gpio_set_level((gpio_num_t)HALO_PIN_LCD_RST, 1);
  delay(10);
  gpio_set_level((gpio_num_t)HALO_PIN_LCD_RST, 0);
  delay(20);
  gpio_set_level((gpio_num_t)HALO_PIN_LCD_RST, 1);
  delay(120);
  // ST7789V2 initialization sequence for the Waveshare 1.14″ 240 × 135 IPS LCD
  cmd(0x11);  // Sleep Out
  delay(120);
  cmd(0x36, {madctl});
  cmd(0x3A, {0x05});  // 16 bits a pixel (RGB565)
  // RAMCTRL: high byte first (ENDIAN = 0), matching HALO_PX(__builtin_bswap16)
  cmd(0xB0, {0x00, 0xF0});
  cmd(0xB2, {0x0C, 0x0C, 0x00, 0x33, 0x33});
  cmd(0xB7, {0x35});
  cmd(0xBB, {0x19});
  cmd(0xC0, {0x2C});
  cmd(0xC2, {0x01});
  cmd(0xC3, {0x12});
  cmd(0xC4, {0x20});
  cmd(0xC6, {0x0F});  // 60 Hz
  cmd(0xD0, {0xA4, 0xA1});
  cmd(0xE0, {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23});
  cmd(0xE1, {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23});
  cmd(0x21);  // inversion on (IPS panel)

  hc_stage(3);
  nbufs = constrain(buffers, 2, MAX_BUFS);
  for (int i = 0; i < nbufs; i++) {
    bufs[i] = (uint16_t *)heap_caps_aligned_alloc(4, MAX_PX * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!bufs[i]) {
      LOG("display: no DMA memory\n");
      return false;
    }
    memset(bufs[i], 0, MAX_PX * 2);
  }
  free_sem = xSemaphoreCreateCounting(nbufs, nbufs);
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {  // black, band by band — the way frames go
    uint16_t *b = hd_buffer();
    memset(b, 0, MAX_PX * 2);
    hd_send(0, y, HALO_W, min(HALO_ROWS, HALO_H - y));
  }
  hd_wait_idle();
  cmd(0x29);  // Display On — black already
  hd_set_brightness(brightness);

  const esp_timer_create_args_t ta = {te_tick, nullptr, ESP_TIMER_TASK, "halo_te", true};
  if (esp_timer_create(&ta, &te_timer) == ESP_OK) esp_timer_start_periodic(te_timer, 16667);
  halo_command("lcd", [](const char *a) {
    unsigned v = 0;
    int ox = 0, oy = 0;
    if (sscanf(a, "madctl %x", &v) == 1) madctl_req = v & 0xFF;
    else if (sscanf(a, "inv %u", &v) == 1) invert_req = v ? 1 : 0;
    else if (sscanf(a, "off %d %d", &ox, &oy) == 2 && ox >= -1 && oy >= -1) off_x_req = ox, off_y_req = oy, off_req = 1;
    else if (!strcmp(a, "test")) test_req = true;
    else if (sscanf(a, "mhz %u", &v) == 1 && v >= 5 && v <= 80) hz_req = v * 1000000;
    else return (void)Serial.println("lcd madctl HEX | lcd inv 0|1 | lcd off X Y | lcd test | lcd mhz N (5..80)");
    halo_damage_all();
  });
  LOG("display: ST7789 ok, %d x %d, SPI %d MHz, madctl %02x, %d DMA buffers\n", HALO_W, HALO_H, (int)(spi_hz / 1000000),
      madctl, nbufs);
  return true;
}

#endif  // HALO_BOARD_S3GEEK
