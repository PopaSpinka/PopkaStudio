// JC3636W518: quad-SPI display driver for the round 360x360 ST77916 IPS panel.
//
// Unlike the AMOLED port, the panel's TE line is not wired to any GPIO on this PCB (board.h). Frames run free-paced
// via software 60 Hz slots in hd_wait_te(), and hd_te_period() returns 0 so lead/chase scheduling stays disabled.
//
// Uses esp_lcd_panel_io_spi on SPI2_HOST with 32-bit QSPI command words and internal DMA band buffers.
#include <sdkconfig.h>
#if defined(HALO_BOARD_JC3636)  // this board's port: other boards build their own
#include "halo_jc3636.h"

#include <driver/gpio.h>
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstring>

// ---------- Panel commands ----------
#define ST_SLPOUT 0x11
#define ST_DISPOFF 0x28
#define ST_DISPON 0x29
#define ST_CASET 0x2A
#define ST_RASET 0x2B
#define ST_RAMWR 0x2C
#define ST_MADCTL 0x36
#define ST_COLMOD 0x3A

// Vendor initialization table (216 commands, extracted programmatically from ESP32_Display_Panel esp_lcd_st77916.c).
struct StInit {
  uint8_t cmd;
  uint8_t data[14];
  uint8_t len;
  uint8_t delay_ms;
};
static const StInit st_init[] = {
#include "st77916_init.inc"
};

// ---------- Transfer queue ----------
#define HD_MAX_BUFS 4

static esp_lcd_panel_io_handle_t io_;
static uint16_t *bufs_[HD_MAX_BUFS];
static int nbufs_;
static int next_buf_;                  // next buffer index returned by hd_buffer()
// FIFO of buffers handed out by hd_buffer() / hd_buffer2() and awaiting hd_send() in matching order.
static int handed_q_[HD_MAX_BUFS];
static int handed_n_, handed_head_;
static SemaphoreHandle_t free_sem_;    // count of currently free DMA buffers
static volatile uint32_t timeouts_;    // count of DMA wait timeouts
static volatile uint32_t sent_;        // total bands enqueued
static bool power_ = true;
static uint8_t level_ = 100;

static bool IRAM_ATTR on_color_done(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t yield = pdFALSE;
  xSemaphoreGiveFromISR(free_sem_, &yield);
  return yield == pdTRUE;
}

// Quad-SPI 32-bit command word: opcode (0x02 for 1-line command, 0x32 for 4-line pixel write) in bits 31..24,
// panel command in bits 15..8. esp_lcd_panel_io_spi does not synthesize the QSPI opcode itself.
#define ST_OP_CMD 0x02
#define ST_OP_COLOR 0x32
static inline int qspi_cmd(uint8_t cmd, uint8_t opcode) {
  return (int)((uint32_t)opcode << 24 | (uint32_t)cmd << 8);
}

static inline void tx(uint8_t cmd, const uint8_t *data, size_t n) {
  esp_lcd_panel_io_tx_param(io_, qspi_cmd(cmd, ST_OP_CMD), data, n);
}

// Serializes SPI/DMA access between frame_task and serial/touch diagnostic probes (fill, calib, dot, rotate, power).
static SemaphoreHandle_t disp_mux_;

static inline void disp_lock() {
  if (disp_mux_) xSemaphoreTake(disp_mux_, portMAX_DELAY);
}
static inline void disp_unlock() {
  if (disp_mux_) xSemaphoreGive(disp_mux_);
}

static int rot_;            // current rotation (applied to MADCTL during hd_begin and on hd_set_rotation)
static int gap_x_, gap_y_;  // controller RAM window offset (set on 180° flip or via `gap` command)

static void set_window(int x0, int x1, int y0, int y1) {
  const int ox = HALO_PANEL_X + gap_x_, oy = gap_y_;
  const uint8_t cx[4] = {uint8_t((x0 + ox) >> 8), uint8_t(x0 + ox), uint8_t((x1 + ox) >> 8), uint8_t(x1 + ox)};
  const uint8_t cy[4] = {uint8_t((y0 + oy) >> 8), uint8_t(y0 + oy), uint8_t((y1 + oy) >> 8), uint8_t(y1 + oy)};
  tx(ST_CASET, cx, 4);
  tx(ST_RASET, cy, 4);
}

bool hd_begin(uint32_t hz, int buffers, uint8_t brightness) {
  if (io_) return true;
  nbufs_ = buffers < 2 ? 2 : (buffers > HD_MAX_BUFS ? HD_MAX_BUFS : buffers);

  // PWM backlight: initialize dark before panel init to avoid flashing uninitialized panel RAM.
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE, t.duty_resolution = LEDC_TIMER_10_BIT;
  t.timer_num = LEDC_TIMER_0, t.freq_hz = 1220, t.clk_cfg = LEDC_AUTO_CLK;
  ledc_timer_config(&t);
  ledc_channel_config_t ch = {};
  ch.gpio_num = HALO_PIN_BL, ch.speed_mode = LEDC_LOW_SPEED_MODE, ch.channel = LEDC_CHANNEL_0;
  ch.timer_sel = LEDC_TIMER_0, ch.duty = 0;
  ledc_channel_config(&ch);

  spi_bus_config_t bus = {};
  bus.data0_io_num = HALO_PIN_SD0, bus.data1_io_num = HALO_PIN_SD1;
  bus.sclk_io_num = HALO_PIN_SCLK;
  bus.data2_io_num = HALO_PIN_SD2, bus.data3_io_num = HALO_PIN_SD3;
  bus.max_transfer_sz = HALO_ROWS * HALO_W * 2 + 64;
  bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  LOG("lcd: spi bus ok\n");

  esp_lcd_panel_io_spi_config_t iocfg = {};
  iocfg.cs_gpio_num = HALO_PIN_CS;
  iocfg.dc_gpio_num = -1;  // QSPI mode: command/data selection is encoded in the 32-bit command word
  iocfg.spi_mode = 0;
  iocfg.pclk_hz = hz;
  iocfg.trans_queue_depth = 10;
  iocfg.lcd_cmd_bits = 32;
  iocfg.lcd_param_bits = 8;
  iocfg.flags.quad_mode = 1;
  iocfg.on_color_trans_done = on_color_done;
  if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &iocfg, &io_) != ESP_OK) return false;
  LOG("lcd: panel io ok\n");

  // Hardware reset sequence per ST77916 datasheet.
  gpio_config_t rst = {};
  rst.pin_bit_mask = 1ULL << HALO_PIN_RST, rst.mode = GPIO_MODE_OUTPUT;
  gpio_config(&rst);
  gpio_set_level((gpio_num_t)HALO_PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(10));
  gpio_set_level((gpio_num_t)HALO_PIN_RST, 0);
  vTaskDelay(pdMS_TO_TICKS(10));
  gpio_set_level((gpio_num_t)HALO_PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(120));

  for (const StInit &c : st_init) {
    tx(c.cmd, c.data, c.len);
    if (c.delay_ms) vTaskDelay(pdMS_TO_TICKS(c.delay_ms));
  }
  const uint8_t colmod = 0x55;  // RGB565
  tx(ST_COLMOD, &colmod, 1);
  // Apply MADCTL from saved rotation (restored by settings_load before hd_begin runs).
  hd_set_rotation(rot_);
  tx(ST_DISPON, nullptr, 0);
  LOG("lcd: panel init sent (%d cmds)\n", (int)(sizeof(st_init) / sizeof(st_init[0])));

  // Band buffers in internal DMA RAM (PSRAM DMA stalls on memory bandwidth).
  disp_mux_ = xSemaphoreCreateMutex();
  free_sem_ = xSemaphoreCreateCounting(HD_MAX_BUFS, 0);
  if (!disp_mux_ || !free_sem_) {
    io_ = nullptr;
    return false;
  }
  const size_t bytes = size_t(HALO_ROWS) * HALO_W * 2;
  for (int i = 0; i < nbufs_; ++i) {
    bufs_[i] = (uint16_t *)heap_caps_aligned_alloc(16, bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!bufs_[i]) {
      io_ = nullptr;
      return false;
    }
    memset(bufs_[i], 0, bytes);
  }

  // Clear full panel RAM to black before turning backlight on.
  for (int y = 0; y < HALO_H; y += HALO_ROWS) {
    const int rows = (y + HALO_ROWS <= HALO_H) ? HALO_ROWS : (HALO_H - y);
    set_window(0, HALO_W - 1, y, y + rows - 1);
    esp_lcd_panel_io_tx_color(io_, qspi_cmd(ST_RAMWR, ST_OP_COLOR), bufs_[0], size_t(rows) * HALO_W * 2);
    if (xSemaphoreTake(free_sem_, pdMS_TO_TICKS(200)) != pdTRUE) ++timeouts_;
  }
  // All buffers are now idle: seed the counting semaphore with nbufs_ permits.
  while (uxSemaphoreGetCount(free_sem_) > 0) xSemaphoreTake(free_sem_, 0);
  for (int i = 0; i < nbufs_; ++i) xSemaphoreGive(free_sem_);

  LOG("lcd: cleared, timeouts %lu\n", (unsigned long)timeouts_);
  hd_set_brightness(brightness);
  return true;
}

uint16_t *hd_buffer() {
  if (xSemaphoreTake(free_sem_, pdMS_TO_TICKS(200)) != pdTRUE) {
    ++timeouts_;
    if (timeouts_ <= 5) LOG("lcd: buffer timeout #%lu\n", (unsigned long)timeouts_);
    // Avoid aliasing two cores onto the same buffer if another slot exists.
    const int last = handed_n_ ? handed_q_[(handed_head_ + handed_n_ - 1) % HD_MAX_BUFS] : next_buf_;
    return bufs_[(last + (handed_n_ ? 1 : 0)) % nbufs_];
  }
  const int idx = next_buf_;
  next_buf_ = (next_buf_ + 1) % nbufs_;
  if (handed_n_ < HD_MAX_BUFS) handed_q_[(handed_head_ + handed_n_++) % HD_MAX_BUFS] = idx;
  return bufs_[idx];
}

void hd_buffer2(uint16_t **a, uint16_t **b) {
  *a = hd_buffer();
  *b = hd_buffer();
}

void hd_send(int x0, int y, int w, int rows) {
  if (!io_) return;
  disp_lock();
  const int x1 = x0 + w - 1;
  // Set window per band: esp_lcd_panel_io_spi deasserts CS after every transaction, so cmd = -1 continuation
  // cannot be used; on a round screen each band has its own chord width anyway.
  set_window(x0, x1, y, y + rows - 1);
  ++sent_;
  // Dequeue the oldest handed-out buffer so hd_send() order matches hd_buffer().
  int idx = next_buf_;
  if (handed_n_) {
    idx = handed_q_[handed_head_];
    handed_head_ = (handed_head_ + 1) % HD_MAX_BUFS, --handed_n_;
  }
  esp_lcd_panel_io_tx_color(io_, qspi_cmd(ST_RAMWR, ST_OP_COLOR), bufs_[idx], size_t(rows) * w * 2);
  disp_unlock();
}

void hd_wait_idle() {
  if (!io_ || !free_sem_) return;
  // Take all nbufs_ permits to confirm every in-flight DMA has completed, then return exactly as many as taken.
  int got = 0;
  for (int i = 0; i < nbufs_; ++i) {
    if (xSemaphoreTake(free_sem_, pdMS_TO_TICKS(200)) == pdTRUE) ++got;
    else ++timeouts_;
  }
  for (int i = 0; i < got; ++i) xSemaphoreGive(free_sem_);
}

// ---------- Rotation & RAM window offset ----------
// MADCTL bits: MY 0x80 (row mirror), MX 0x40 (column mirror), MV 0x20 (axis swap).
void hd_set_gap(int gx, int gy) {
  gap_x_ = gx, gap_y_ = gy;
}

void hd_get_gap(int *gx, int *gy) {
  if (gx) *gx = gap_x_;
  if (gy) *gy = gap_y_;
}

void hd_set_rotation(int r) {
  rot_ = r & 3;
  static const uint8_t M[4] = {0x00, 0x60, 0xC0, 0xA0};  // 0°, 90°, 180°, 270°
  // Panel active area is offset by HALO_PANEL_GAP rows relative to controller RAM; compensate when flipped 180°.
  gap_y_ = (rot_ == 2) ? HALO_PANEL_GAP : 0;
  gap_x_ = 0;
  if (io_) {
    disp_lock();
    hd_wait_idle();
    tx(ST_MADCTL, &M[rot_], 1);
    disp_unlock();
  }
}

int hd_rotation() {
  return rot_;
}

static void tx_color_sync(const uint16_t *p, size_t bytes) {
  // Consume one permit before starting DMA so on_color_done() restores count to nbufs_ without overflowing free_sem_.
  if (xSemaphoreTake(free_sem_, pdMS_TO_TICKS(200)) != pdTRUE) {
    ++timeouts_;
    return;
  }
  esp_lcd_panel_io_tx_color(io_, qspi_cmd(ST_RAMWR, ST_OP_COLOR), p, bytes);
  hd_wait_idle();
}

// Direct calibration pattern bypassing the frame engine: 4 px border, edge ticks, center cross, and a top marker.
void hd_calib() {
  if (!io_) return;
  disp_lock();
  hd_wait_idle();
  uint16_t *row = bufs_[0];
  const int W = HALO_W, H = HALO_H;
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      const bool frame = x < 4 || y < 4 || x >= W - 4 || y >= H - 4;
      const bool markx = (y < 4 || y >= H - 4) && x >= W / 2 - 10 && x < W / 2 + 10;
      const bool marky = (x < 4 || x >= W - 4) && y >= H / 2 - 10 && y < H / 2 + 10;
      const bool cross = (y >= H / 2 - 2 && y < H / 2 + 2 && x >= W / 2 - 20 && x < W / 2 + 20) ||
                         (x >= W / 2 - 2 && x < W / 2 + 2 && y >= H / 2 - 20 && y < H / 2 + 20);
      const bool top = y >= 20 && y < 40 && x >= W / 2 - 20 && x < W / 2 + 20;
      row[x] = (frame || markx || marky || cross || top) ? 0xFFFF : 0x0000;
    }
    set_window(0, W - 1, y, y);
    tx_color_sync(row, size_t(W) * 2);
  }
  disp_unlock();
}

void hd_fill(uint16_t color) {
  if (!io_) return;
  disp_lock();
  hd_wait_idle();
  uint16_t *p = bufs_[0];
  const int rows = HALO_ROWS;
  for (int i = 0; i < rows * HALO_W; ++i) p[i] = color;
  for (int y = 0; y < HALO_H; y += rows) {
    const int h = (y + rows <= HALO_H) ? rows : (HALO_H - y);
    set_window(0, HALO_W - 1, y, y + h - 1);
    tx_color_sync(p, size_t(h) * HALO_W * 2);
  }
  disp_unlock();
}

void hd_dot(int x, int y) {
  if (!io_) return;
  const int R = 6;
  const int x0 = x - R < 0 ? 0 : x - R, x1 = x + R >= HALO_W ? HALO_W - 1 : x + R;
  const int y0 = y - R < 0 ? 0 : y - R, y1 = y + R >= HALO_H ? HALO_H - 1 : y + R;
  if (x1 < x0 || y1 < y0) return;
  disp_lock();
  hd_wait_idle();
  const int w = x1 - x0 + 1, h = y1 - y0 + 1;
  uint16_t *p = bufs_[0];
  for (int i = 0; i < w * h; ++i) p[i] = 0xE0FF;
  set_window(x0, x1, y0, y1);
  tx_color_sync(p, size_t(w) * h * 2);
  disp_unlock();
}

// ---------- Software frame pacing (no hardware TE) ----------
// frame_task runs at priority 5 on core 1 (above loopTask at priority 1), so hd_wait_te() serves as its yield point
// paced to 60 slots/s. hd_te_period() returns 0 so lead/chase scanline scheduling stays off.
#define HD_SLOT_US 16667  // 60 frames per second

static int64_t te_epoch_;

bool hd_wait_te(uint32_t count, uint32_t timeout_ms) {
  if (!te_epoch_) te_epoch_ = esp_timer_get_time();
  const int64_t due = te_epoch_ + (int64_t)count * HD_SLOT_US;
  const int64_t limit = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
  int64_t now = esp_timer_get_time();
  if (now >= due) return true;  // slot already passed
  const int64_t wake = due < limit ? due : limit;
  const int32_t ms = (int32_t)((wake - now) / 1000);
  if (ms > 0) vTaskDelay(pdMS_TO_TICKS(ms));
  return true;
}

uint32_t hd_te_count() {
  if (!te_epoch_) te_epoch_ = esp_timer_get_time();
  return (uint32_t)((esp_timer_get_time() - te_epoch_) / HD_SLOT_US);
}

void hd_te_snapshot(uint32_t *count, uint32_t *rise) {
  const uint32_t c = hd_te_count();
  if (count) *count = c;
  if (rise) *rise = (uint32_t)(te_epoch_ + (int64_t)c * HD_SLOT_US);
}

uint32_t hd_te_period() {
  return 0;  // no hardware scanline TE
}

uint32_t hd_te_rise() {
  uint32_t rise = 0;
  hd_te_snapshot(nullptr, &rise);
  return rise;
}

uint32_t hd_te_blank() {
  return 0;
}

// ---------- Brightness & display power ----------
void hd_set_brightness(uint8_t level) {
  if (level > 100) level = 100;
  level_ = level;
  const uint32_t duty = power_ ? (1023u * level_) / 100u : 0u;
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void hd_set_power(bool on) {
  power_ = on;
  hd_set_brightness(level_);
  if (!io_) return;
  disp_lock();
  hd_wait_idle();
  tx(on ? ST_DISPON : ST_DISPOFF, nullptr, 0);
  disp_unlock();
}

// halo_display_is_on() is owned by halo_jc3636_frame.cpp (tracks deferred display power requests).

int hd_buffers() {
  return nbufs_;
}

void hd_state(int *fly, int *queued, int *free_bufs) {
  const int free_now = (int)uxSemaphoreGetCount(free_sem_);
  if (fly) *fly = nbufs_ - free_now;
  if (queued) *queued = nbufs_ - free_now;
  if (free_bufs) *free_bufs = free_now;
}

void hd_regs(char *out, int n) {
  snprintf(out, n, "sent %lu timeouts %lu free %d", (unsigned long)sent_, (unsigned long)timeouts_,
           (int)uxSemaphoreGetCount(free_sem_));
}

#endif  // HALO_BOARD_JC3636
