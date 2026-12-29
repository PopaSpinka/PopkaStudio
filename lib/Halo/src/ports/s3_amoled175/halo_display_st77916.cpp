// The ESP32-S3-Touch-LCD-1.85B's display for Halo: a round 360 × 360 IPS LCD, an ST77916 on QSPI (four data lines, no
// D/C pin, write-only), with a PWM backlight and no TE line. It is the same kind of driver as the LCD 1.83's
// (halo_display_st7789.cpp): ESP-IDF's esp_lcd "spi" panel IO owns SPI2, its DMA channel and CS; pixels are queued with
// esp_lcd_panel_io_tx_color, "sent" comes as an interrupt callback that frees the band's buffer (a counting semaphore).
//
// QSPI protocol (as esp_lcd_st77916 and Waveshare's BSP): a 32-bit opcode + register byte goes out first, then its
// parameter bytes or pixels on all four data lines:
//   command 0x02, 0x00, cmd, 0x00 + data; pixels 0x32, 0x00, 0x2C, 0x00 + RGB565 (high byte first);
//   the window is CASET (0x2A), RASET (0x2B), then RAMWR (0x2C).
// The panel is version 2 on the boards tried (its ID at register 0x04 is 00 02 7f 7f); both of Waveshare's initialization
// tables are in halo_st77916_init.h, chosen by the ID.
//
// No TE line: a 60 Hz timer steps the frames, as on the LCD 1.83 (HALO_NO_TE: the frame engine draws every frame ahead).
//
// Brightness: the backlight's PWM (GPIO5), on a cube (bl_duty). A lit screen holds the board up (halo_stay_awake), as
// the light has no output in real sleep; only a dark screen really sleeps.
#include <sdkconfig.h>
#if CONFIG_IDF_TARGET_ESP32S3 && defined(HALO_BOARD_LCD185B)  // only this board of the port
#include "halo_s3.h"
#include "halo_st77916_init.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_lcd_io_spi.h>
#include <esp_lcd_panel_io.h>

#define MAX_PX (HALO_ROWS * HALO_W)
#define MAX_BUFS 4

static esp_lcd_panel_io_handle_t io;
static uint16_t *bufs[MAX_BUFS];
static int nbufs, next_buf;
static SemaphoreHandle_t free_sem;
static volatile int madctl_req = -1, invert_req = -1, hz_req = -1;
static volatile bool test_req;
static uint32_t spi_hz;
static uint8_t madctl = 0x00;  // MADCTL: MY 0x80, MX 0x40, MV 0x20, ML 0x10; RGB order (bit 3 clear)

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

void hd_buffer2(uint16_t **a, uint16_t **b) {
  *a = hd_buffer();
  const uint32_t t0 = trace_now();
  take_free();
  if (trace_now() - t0 >= 5) trace_span(TR_BLIT_WAIT, t0);
  *b = bufs[(next_buf + 1) % nbufs];
}

// A 32-bit QSPI command/address followed by 0..n parameter bytes
static void qparam(uint8_t c, const uint8_t *d, size_t n) {
  esp_lcd_panel_io_tx_param(io, (int)((0x02u << 24) | ((uint32_t)c << 8)), d, n);
}

static void window(int x0, int y0, int x1, int y1) {
  const uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
  const uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
  qparam(0x2A, ca, 4);
  qparam(0x2B, ra, 4);
}

void hd_send(int x0, int y, int w, int rows) {
  window(x0, y, x0 + w - 1, y + rows - 1);
  esp_lcd_panel_io_tx_color(io, (int)((0x32u << 24) | (0x2Cu << 8)), bufs[next_buf], (size_t)w * rows * 2);
  next_buf = (next_buf + 1) % nbufs;
}

static void test_rect(int x, int y, int w, int h, uint16_t rgb565) {
  for (int i = 0; i < nbufs; i++) take_free();
  uint16_t *b = bufs[0];
  for (int i = 0; i < w * h; i++) b[i] = HALO_PX(rgb565);
  window(x, y, x + w - 1, y + h - 1);
  esp_lcd_panel_io_tx_color(io, (int)((0x32u << 24) | (0x2Cu << 8)), b, (size_t)w * h * 2);
  take_free();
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
  bool again = false;
  if (madctl_req >= 0) {
    madctl = madctl_req, madctl_req = -1, again = true;
    qparam(0x36, &madctl, 1);
  }
  if (invert_req >= 0) qparam(invert_req ? 0x21 : 0x20, nullptr, 0), invert_req = -1;
  if (hz_req > 0) {
    esp_lcd_panel_io_del(io), io = nullptr;
    if (!io_open(hz_req)) io_open(spi_hz);
    else spi_hz = hz_req;
    hz_req = -1, again = true;
    LOG("display: QSPI %.1f MHz\n", spi_hz / 1e6f);
  }
  if (again) halo_damage_all();
  if (test_req) test_req = false, test_pattern();
}

#define BL_BITS 13
#define BL_HZ 4800
#define BL_MAX ((1 << BL_BITS) - 1)
static uint8_t bl_level = 180;
static bool lit = true;
static uint32_t slpin_ms;
static uint32_t slpout_ms;
static uint32_t bl_duty(uint8_t level) {
  return level ? max(1, (int)((uint64_t)level * level * level * BL_MAX / 16581375)) : 0;
}
static bool bl_begin() {
  return ledcAttach(HALO_PIN_LCD_BL, BL_HZ, BL_BITS) && ledcWrite(HALO_PIN_LCD_BL, 0);
}
static void bl_show() {
  ledcWrite(HALO_PIN_LCD_BL, lit ? bl_duty(bl_level) : 0);
}
void hd_set_brightness(uint8_t level) {
  bl_level = level;
  bl_show();
}

static void panel_regs() {
  qparam(0x36, &madctl, 1);
  const uint8_t cm = 0x55;
  qparam(0x3A, &cm, 1);
  qparam(0x21, nullptr, 0);  // inversion on (IPS panel, as Waveshare's BSP)
}

void hd_set_power(bool on) {
  if (on != lit) halo_stay_awake(on);
  lit = on;
  if (!on) {
    bl_show();
    if (!slpin_ms) {
      const uint32_t up = millis() - slpout_ms;
      if (slpout_ms && up < 125) delay(125 - up);
      qparam(0x28, nullptr, 0);
      qparam(0x10, nullptr, 0);
      slpin_ms = millis() | 1;
    }
    return;
  }
  if (slpin_ms) {
    const uint32_t gone = millis() - slpin_ms;
    if (gone < 125) delay(125 - gone);
    qparam(0x11, nullptr, 0);
    delay(120);
    panel_regs();
    qparam(0x29, nullptr, 0);
    slpin_ms = 0, slpout_ms = millis() | 1;
    halo_damage_all();
  }
  bl_show();
}

void hd_raw_cmd(uint8_t cmd, int data) {
  if (data >= 0) {
    const uint8_t d = (uint8_t)data;
    qparam(cmd, &d, 1);
  } else {
    qparam(cmd, nullptr, 0);
  }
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
static portMUX_TYPE te_mux = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t te_timer;

static void te_tick(void *) {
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
  ulTaskNotifyTake(pdTRUE, 0);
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
  return 0;
}

void hd_regs(char *out, int n) {
  snprintf(out, n, "qspi %.1f MHz, madctl %02x, ticks from the timer", spi_hz / 1e6f, madctl);
}

// ---------- The panel's init table ----------
static void run_init(const uint8_t *tab, size_t n) {
  size_t i = 0;
  while (i + 3 <= n) {
    const uint8_t c = tab[i], len = tab[i + 1], delay_ms = tab[i + 2];
    i += 3;
    if (i + len > n) break;
    if (c != 0x29) qparam(c, tab + i, len);  // Display On comes after the first black frame
    i += len;
    if (delay_ms) delay(delay_ms);
  }
}

static bool io_open_at(uint32_t hz, esp_lcd_panel_io_handle_t *out) {
  esp_lcd_panel_io_spi_config_t ic = {};
  ic.cs_gpio_num = HALO_PIN_LCD_CS;
  ic.dc_gpio_num = -1;
  ic.spi_mode = 0;
  ic.pclk_hz = hz;
  ic.trans_queue_depth = MAX_BUFS + 2;
  ic.on_color_trans_done = on_sent;
  ic.lcd_cmd_bits = 32;
  ic.lcd_param_bits = 8;
  ic.flags.quad_mode = true;
  return esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ic, out) == ESP_OK;
}

static bool io_open(uint32_t hz) {
  return io_open_at(hz, &io);
}

bool hd_begin(uint32_t hz, int buffers, uint8_t brightness) {
  for (int p : {HALO_PIN_TP_INT, HALO_PIN_BOOT})
    if (p >= 0) gpio_wakeup_disable((gpio_num_t)p), gpio_intr_disable((gpio_num_t)p);
  halo_stay_awake(true);
  if (!bl_begin()) LOG("display: the backlight's PWM did not start\n");
  bl_level = brightness;
  spi_hz = hz;

  hc_stage(1);
  spi_bus_config_t bc = {};
  bc.sclk_io_num = HALO_PIN_LCD_SCLK;
  bc.data0_io_num = HALO_PIN_LCD_D0;
  bc.data1_io_num = HALO_PIN_LCD_D1;
  bc.data2_io_num = HALO_PIN_LCD_D2;
  bc.data3_io_num = HALO_PIN_LCD_D3;
  bc.data4_io_num = bc.data5_io_num = bc.data6_io_num = bc.data7_io_num = -1;
  bc.max_transfer_sz = MAX_PX * 2;
  bc.flags = SPICOMMON_BUSFLAG_QUAD;
  if (spi_bus_initialize(SPI2_HOST, &bc, SPI_DMA_CH_AUTO) != ESP_OK) {
    LOG("display: the QSPI bus did not start\n");
    return false;
  }

  hc_stage(2);
  gpio_set_direction((gpio_num_t)HALO_PIN_LCD_RST, GPIO_MODE_OUTPUT);
  gpio_set_level((gpio_num_t)HALO_PIN_LCD_RST, 0);
  delay(10);
  gpio_set_level((gpio_num_t)HALO_PIN_LCD_RST, 1);
  delay(120);

  // Which ST77916 initialization table: read the panel's ID at 0x04 (the BSP's slow temporary IO)
  uint8_t id[4] = {};
  bool id_ok = false;
  esp_lcd_panel_io_handle_t id_io = nullptr;
  if (io_open_at(3000000, &id_io)) {
    id_ok = esp_lcd_panel_io_rx_param(id_io, (int)((0x0Bu << 24) | (0x04u << 8)), id, sizeof id) == ESP_OK;
    esp_lcd_panel_io_del(id_io);
  }
  const bool v1 = id_ok && id[0] == 0x00 && id[1] == 0x7f && id[2] == 0x7f && id[3] == 0x7f;
  LOG("display: ST77916 ID %s %02x %02x %02x %02x (%s table)\n", id_ok ? "ok" : "not read", id[0], id[1], id[2], id[3],
      v1 ? "v1" : "v2");

  if (!io_open(spi_hz)) {
    LOG("display: the panel's QSPI port did not start\n");
    return false;
  }
  qparam(0x36, &madctl, 1);
  const uint8_t cm = 0x55;
  qparam(0x3A, &cm, 1);
  if (v1) run_init(st77916_init_v1, sizeof st77916_init_v1);
  else run_init(st77916_init_v2, sizeof st77916_init_v2);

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
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {
    uint16_t *b = hd_buffer();
    memset(b, 0, MAX_PX * 2);
    hd_send(0, y, HALO_W, min(HALO_ROWS, HALO_H - y));
  }
  hd_wait_idle();
  qparam(0x29, nullptr, 0);  // Display On — black already
  hd_set_brightness(brightness);

  const esp_timer_create_args_t ta = {te_tick, nullptr, ESP_TIMER_TASK, "halo_te", true};
  if (esp_timer_create(&ta, &te_timer) == ESP_OK) esp_timer_start_periodic(te_timer, 16667);
  halo_command("lcd", [](const char *a) {
    unsigned v = 0;
    if (sscanf(a, "madctl %x", &v) == 1) madctl_req = v & 0xFF;
    else if (sscanf(a, "inv %u", &v) == 1) invert_req = v ? 1 : 0;
    else if (!strcmp(a, "test")) test_req = true;
    else if (sscanf(a, "mhz %u", &v) == 1 && v >= 5 && v <= 80) hz_req = v * 1000000;
    else return (void)Serial.println("lcd madctl HEX | lcd inv 0|1 | lcd test | lcd mhz N (5..80)");
    if (test_req) halo_damage(HALO_W / 2, HALO_H / 2, HALO_W / 2 + 1, HALO_H / 2 + 1);
    else halo_damage_all();
  });
  LOG("display: ST77916 ok, %d x %d, QSPI %d MHz, %d DMA buffers\n", HALO_W, HALO_H, (int)(spi_hz / 1000000), nbufs);
  return true;
}

#endif  // CONFIG_IDF_TARGET_ESP32S3 && HALO_BOARD_LCD185B
