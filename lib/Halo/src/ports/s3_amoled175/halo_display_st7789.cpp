// The ESP32-S3-Touch-LCD-1.83's display for Halo: not an AMOLED but an IPS LCD — an ST7789P, 240 × 284 of its 240 × 320,
// on plain SPI (one data line and a D/C pin), write only. Everything else on this board is the AMOLED 1.8's (board.h,
// halo_s3.h): the frame engine (halo_frame.cpp) talks to its panel only through the hd_* calls below, as it does to the
// CO5300's (halo_display.cpp — that file is not built for this board, this one only for it).
//
// The bus and the queue are the ESP32-C6-LCD-1.47's (ports/c6_lcd147/halo_c6_display.cpp — the same panel chip):
// ESP-IDF's esp_lcd "spi" panel IO on SPI2 owns the bus and its DMA channel and drives D/C and CS;
//   * pixels — esp_lcd_panel_io_tx_color: queued, does not wait; "sent" comes as a callback from the interrupt and frees
//     the band's buffer (a counting semaphore);
//   * a window — CASET (0x2A), RASET (0x2B), then the pixels after RAMWR (0x2C). The window runs to the bottom of the
//     screen: the next band right under this one with the same columns goes after RAMWRC (0x3C, "write on") with no
//     window commands. A command waits until the queued pixels are out (the driver's rule).
// The glass shows 284 of the panel's 320 rows, from its row HALO_LCD_Y (halo_s3.h).
//
// No TE line on this board's connector (Waveshare's schematic): a 60 Hz timer gives the frames their step, as on the C6
// (HALO_NO_TE: the frame engine draws every frame ahead, it has no pass to race or follow).
//
// Brightness: the backlight's PWM (GPIO40), on a cube (bl_duty).
// The light has no output while the chip really sleeps (the Arduino core's LEDC, IDF's default sleep mode: seen dark on
// the board, 16 Dec 2026; kept alive on RC_FAST it came out bright instead of dim) — so a lit screen (Always On) keeps
// the chip up (hd_lit, halo_power.cpp): only a dark screen really sleeps. Even duty 1 of 1023 shows the face. Screen
// off: the light off and the panel in Sleep In (~2.9 mA less, measured), its memory kept
#include <sdkconfig.h>
#if CONFIG_IDF_TARGET_ESP32S3 && defined(HALO_BOARD_LCD183)  // only this board of the port: the others — halo_display.cpp
#include "halo_s3.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_lcd_io_spi.h>
#include <esp_lcd_panel_io.h>

#define MAX_PX (HALO_ROWS * HALO_W)
#define MAX_BUFS 4

// MADCTL: MY 0x80, MX 0x40, MV 0x20, ML 0x10; RGB order (bit 3 clear)
#ifndef HALO_LCD_MADCTL
#define HALO_LCD_MADCTL 0x00
#endif

static esp_lcd_panel_io_handle_t io;
static uint16_t *bufs[MAX_BUFS];
static int nbufs, next_buf;
static SemaphoreHandle_t free_sem;
static int last_x = -1, last_w, last_y;  // the last band's window
static volatile int madctl_req = -1, invert_req = -1, hz_req = -1, y_req = -1;
static volatile bool test_req;
static volatile bool cal, cal_dirty;  // lcd cal: the glass's place set by hand (below)
static int cal_r = HALO_GLASS_R;
static uint32_t cal_touch_ms;
static uint32_t spi_hz;
static uint8_t madctl = HALO_LCD_MADCTL;
static int lcd_y = HALO_LCD_Y;  // (lcd y N changes it on a live board)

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

static void window(int x0, int y0, int x1, int y1) {
  y0 += lcd_y, y1 += lcd_y;
  const uint8_t ca[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
  const uint8_t ra[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
  esp_lcd_panel_io_tx_param(io, 0x2A, ca, 4);
  esp_lcd_panel_io_tx_param(io, 0x2B, ra, 4);
}

void hd_send(int x0, int y, int w, int rows) {
  if (cal) {  // (lcd cal: only its frame is shown)
    xSemaphoreGive(free_sem);
    next_buf = (next_buf + 1) % nbufs, last_x = -1;
    return;
  }
  const bool cont = x0 == last_x && w == last_w && y == last_y;
  last_x = x0, last_w = w, last_y = y + rows;
  if (!cont) window(x0, y, x0 + w - 1, HALO_H - 1);  // the window — to the bottom of the screen
  esp_lcd_panel_io_tx_color(io, cont ? 0x3C : 0x2C, bufs[next_buf], w * rows * 2);
  next_buf = (next_buf + 1) % nbufs;
}

// lcd test / lcd cal: where the glass is, by eye. A frame along the screen's edge with round corners of radius cal_r,
// three lines 2 px thick: red at the very edge, green 4 px in, blue 8 px in — the panel's rows above and below the
// screen black. The red line all round, just inside the glass, its corners along the glass's curve: the row (HALO_LCD_Y)
// and the radius (HALO_GLASS_R, board.h) are right. lcd cal — set them by hand: taps move the frame (top third — up a
// row, bottom third — down) and change its corners (the middle: left — 2 px smaller, right — 2 px bigger); the log says
// each; the screen's own frames are not shown meanwhile, its light full. lcd cal again — back

static uint16_t test_px(int x, int y) {
  const int W = HALO_W, H = HALO_H, R = cal_r;
  if (y < 0 || y >= H) return 0;
  const int ex = min(x, W - 1 - x), ey = min(y, H - 1 - y);  // how far in from the nearest side, each way
  float in = min(ex, ey);  // how far in from the frame's outer line
  if (ex < R && ey < R) {
    const float dx = R - ex - 0.5f, dy = R - ey - 0.5f;
    in = R - sqrtf(dx * dx + dy * dy);
    if (in < 0) return 0;
  }
  static const uint16_t LINE[3] = {0xF800, 0x07E0, 0x001F};  // red, green, blue
  const int k = (int)in;
  return k < 10 && k % 4 < 2 ? LINE[k / 4] : 0;
}

static void test_pattern() {  // (the bus is free: hd_wait_idle) the panel's every row, band by band
  for (int i = 0; i < nbufs; i++) take_free();
  for (int y = -lcd_y; y < 320 - lcd_y; y += HALO_ROWS) {
    const int rows = min(HALO_ROWS, 320 - lcd_y - y);
    uint16_t *b = bufs[0];
    for (int r = 0; r < rows; r++)
      for (int x = 0; x < HALO_W; x++) b[r * HALO_W + x] = HALO_PX(test_px(x, y + r));
    window(0, y, HALO_W - 1, y + rows - 1);
    esp_lcd_panel_io_tx_color(io, 0x2C, b, HALO_W * rows * 2);
    take_free();  // sent (the callback gave one back): the buffer is free for the next band
  }
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
}

// The touch task, each report (halo_touch.cpp): while lcd cal is on, a touch's first report moves the frame or changes
// its corners (the touch still goes on to the screen beneath — it keeps the board awake)
void hd_cal_touch(int x, int y) {
  if (!cal) return;
  const uint32_t now = millis(), gap = now - cal_touch_ms;
  cal_touch_ms = now;
  if (gap < 150) return;  // (the same touch's next report)
  if (y < HALO_H / 3) y_req = max(0, lcd_y - 1);
  else if (y >= HALO_H * 2 / 3) y_req = min(320 - HALO_H, lcd_y + 1);
  else cal_r = constrain(cal_r + (x < HALO_W / 2 ? -2 : 2), 4, 100);
  LOG("lcd cal: row %d, corners R%d\n", y_req >= 0 ? y_req : lcd_y, cal_r);
  cal_dirty = true;
  halo_damage(HALO_W / 2, HALO_H / 2, HALO_W / 2 + 1, HALO_H / 2 + 1);  // (a frame: its end draws the frame anew)
}

static bool io_open(uint32_t hz);

static void clear_panel() {  // (the bus is free) the panel's whole memory black, band by band
  for (int i = 0; i < nbufs; i++) take_free();
  uint16_t *b = bufs[0];
  memset(b, 0, MAX_PX * 2);
  for (int y = -lcd_y; y < 320 - lcd_y; y += HALO_ROWS) {
    const int rows = min(HALO_ROWS, 320 - lcd_y - y);
    window(0, y, HALO_W - 1, y + rows - 1);
    esp_lcd_panel_io_tx_color(io, 0x2C, b, HALO_W * rows * 2);
    take_free();
  }
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
}

void hd_wait_idle() {
  for (int i = 0; i < nbufs; i++) take_free();
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
  last_x = -1;  // the next frame's first band — always with its window
  // The bus is free here: what the lcd command asked for (bring-up: which way the panel is turned, its colours, its rows)
  // (madctl, the first row, the clock: the frame that asked for them went out the old way — the whole screen again, the
  // panel's rows outside ours black first)
  bool again = false;
  if (madctl_req >= 0) {
    madctl = madctl_req, madctl_req = -1, again = true;
    esp_lcd_panel_io_tx_param(io, 0x36, &madctl, 1);
  }
  if (invert_req >= 0) esp_lcd_panel_io_tx_param(io, invert_req ? 0x21 : 0x20, nullptr, 0), invert_req = -1;
  if (y_req >= 0) {
    lcd_y = y_req, y_req = -1;
    if (cal) test_req = true;
    else clear_panel(), again = true;
  }
  if (hz_req > 0) {  // (another clock: the port again — the bus is free here)
    esp_lcd_panel_io_del(io), io = nullptr;
    if (!io_open(hz_req)) io_open(spi_hz);
    else spi_hz = hz_req;
    hz_req = -1, again = true;
    LOG("display: SPI %.1f MHz\n", spi_hz / 1e6f);
  }
  if (again && !cal) halo_damage_all();
  if (cal_dirty) cal_dirty = false, test_req = true;
  if (test_req) test_req = false, test_pattern();
}

#define BL_BITS 13    // (8192 steps at 4.8 kHz — the 40 MHz clock's most at that rate: 1024 made a fade's low end steps
#define BL_HZ 4800     // of 50–100 % — seen as flicker, 16 Dec 2026)
#define BL_MAX ((1 << BL_BITS) - 1)
static uint8_t bl_level = 180;
static bool lit = true;          // the screen on (hd_set_power)
static uint32_t slpin_ms;        // the panel sent to Sleep In at (0 — awake)
static uint32_t slpout_ms;       // … and out of it at
// The light's curve: a cube — this LCD's backlight shows a face even at 0.1 % (duty 1 of 1023, seen 16 Dec 2026), so
// the low levels are its useful ones: Always On's default level (24) is about that dimmest still-readable face (7 of
// 8191), full is full
static uint32_t bl_duty(uint8_t level) {
  return level ? max(1, (int)((uint64_t)level * level * level * BL_MAX / 16581375)) : 0;
}
static bool bl_begin() {
  return ledcAttach(HALO_PIN_LCD_BL, BL_HZ, BL_BITS) && ledcWrite(HALO_PIN_LCD_BL, 0);
}
static void bl_write(uint32_t duty) {
  ledcWrite(HALO_PIN_LCD_BL, duty);
}
static void bl_show() {  // the light as it should be now: lcd cal — full; the screen off — none; else the level
  bl_write(cal ? bl_duty(255) : lit ? bl_duty(bl_level) : 0);
}
void hd_set_brightness(uint8_t level) {
  bl_level = level;
  bl_show();
}

bool hd_lit() {  // the screen on (Always On too): the chip stays up — its light has no output in light sleep
  return lit && !slpin_ms;
}

static void panel_regs();
void hd_set_power(bool on) {  // between frames (the bus is free)
  lit = on;
  if (!on) {
    bl_show();
    if (!slpin_ms && !cal) {  // Display Off, Sleep In: the panel's scan and its booster stop, its memory stays
      const uint32_t up = millis() - slpout_ms;  // (Sleep In no sooner than 120 ms after Sleep Out — the datasheet)
      if (slpout_ms && up < 125) delay(125 - up);
      esp_lcd_panel_io_tx_param(io, 0x28, nullptr, 0);
      esp_lcd_panel_io_tx_param(io, 0x10, nullptr, 0);
      slpin_ms = millis() | 1;
    }
    return;
  }
  if (slpin_ms) {  // Sleep Out no sooner than 120 ms after Sleep In, 5 ms before the next command (the datasheet)
    const uint32_t gone = millis() - slpin_ms;
    if (gone < 125) delay(125 - gone);
    esp_lcd_panel_io_tx_param(io, 0x11, nullptr, 0);
    delay(6);
    panel_regs();  // (as set at the start — a panel that lost them would show it wrong)
    esp_lcd_panel_io_tx_param(io, 0x29, nullptr, 0);
    slpin_ms = 0, slpout_ms = millis() | 1;
    halo_damage_all();  // (the whole picture again, in case its memory lost a frame meanwhile — as the 2.06)
  }
  bl_show();
}

void hd_raw_cmd(uint8_t cmd, int data) {  // (debug: lcdcmd) a command, one byte of data or none (−1) — between frames
  const uint8_t d = (uint8_t)data;
  esp_lcd_panel_io_tx_param(io, cmd, data >= 0 ? &d : nullptr, data >= 0 ? 1 : 0);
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
  snprintf(out, n, "spi %.1f MHz, madctl %02x, row %d, ticks from the timer", spi_hz / 1e6f, madctl, lcd_y);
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

// The panel's own defaults, as Waveshare's ESP-IDF BSP for this board leaves them (esp_lcd's ST7789: MADCTL, 16 bits a
// pixel; then inversion on) — at the start and after Sleep Out
static void panel_regs() {
  cmd(0x36, {madctl});
  cmd(0x3A, {0x55});  // 16 bits a pixel
  // RAMCTRL: the pixel's high byte first, as HALO_PX lays it out (0xF0 — the panel's default; said anyway: the C6's
  // maker sequence set little-endian there, and every colour came out swapped)
  cmd(0xB0, {0x00, 0xF0});
  cmd(0x21);  // inversion on: this panel (IPS)
}

bool hd_begin(uint32_t hz, int buffers, uint8_t brightness) {
  // A crash in sleep leaves the touch's and the motion sensor's pins "wake on level" with their interrupt on — a restart
  // keeps that, and the first interrupt (their service is installed later) looped: halo_display.cpp. Reset them first
  for (int p : {HALO_PIN_TP_INT, HALO_PIN_IMU_INT1, HALO_PIN_BOOT})
    gpio_wakeup_disable((gpio_num_t)p), gpio_intr_disable((gpio_num_t)p);
  // The light stays off until the panel's memory is black
  if (!bl_begin()) LOG("display: the backlight's PWM did not start\n");
  bl_level = brightness;
  spi_hz = hz;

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
  cmd(0x11);  // Sleep Out
  delay(120);
  panel_regs();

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
  clear_panel();
  cmd(0x29);  // Display On — black already
  hd_set_brightness(brightness);

  const esp_timer_create_args_t ta = {te_tick, nullptr, ESP_TIMER_TASK, "halo_te", true};
  if (esp_timer_create(&ta, &te_timer) == ESP_OK) esp_timer_start_periodic(te_timer, 16667);
  // lcd madctl HEX | lcd inv 0|1 | lcd y N | lcd test | lcd mhz N — the panel's way, colours, first row, edges, clock
  halo_command("lcd", [](const char *a) {
    unsigned v = 0;
    if (sscanf(a, "madctl %x", &v) == 1) madctl_req = v & 0xFF;
    else if (sscanf(a, "inv %u", &v) == 1) invert_req = v ? 1 : 0;
    else if (sscanf(a, "y %u", &v) == 1 && v <= 320 - HALO_H) y_req = v;
    else if (!strcmp(a, "test")) test_req = true;
    else if (sscanf(a, "bl %u", &v) == 1) return (void)(bl_write(min(v, (unsigned)BL_MAX)), LOG("lcd bl %u of %d\n", min(v, (unsigned)BL_MAX), BL_MAX));
    else if (!strncmp(a, "cal", 3)) {
      cal = !cal, cal_dirty = cal;
      bl_show();
      LOG("lcd cal %s: row %d, corners R%d%s\n", cal ? "on" : "off", lcd_y, cal_r,
          cal ? " — tap: top third up, bottom third down, middle left / right — corners smaller / bigger" : "");
      if (cal) return halo_damage(HALO_W / 2, HALO_H / 2, HALO_W / 2 + 1, HALO_H / 2 + 1);
    }
    else if (sscanf(a, "mhz %u", &v) == 1 && v >= 5 && v <= 80) hz_req = v * 1000000;
    else return (void)Serial.println("lcd madctl HEX | lcd inv 0|1 | lcd y N | lcd test | lcd cal | lcd bl DUTY | lcd mhz N (5..80)");
    if (test_req) halo_damage(HALO_W / 2, HALO_H / 2, HALO_W / 2 + 1, HALO_H / 2 + 1);  // (a frame, not drawn over the test)
    else halo_damage_all();
  });
  LOG("display: ST7789 ok, %d x %d from row %d, SPI %d MHz, %d DMA buffers\n", HALO_W, HALO_H, lcd_y,
      (int)(spi_hz / 1000000), nbufs);
  return true;
}

#endif  // CONFIG_IDF_TARGET_ESP32S3 && HALO_BOARD_LCD183
