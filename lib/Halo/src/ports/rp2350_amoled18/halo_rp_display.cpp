// The RP2350-Touch-AMOLED-1.8's display for Halo: a CO5300 over QSPI — the ESP32-S3 1.8's panel (halo_display.cpp of
// ports/s3_amoled175 tells its protocol), here on a PIO state machine and one DMA channel.
//
// The RP2350 has no QSPI controller for a panel: two PIO instructions make one — four data lines out with the clock low,
// then the clock high. A FIFO word is 32 bits, its top nibble first; the DMA swaps the bytes of each word, so the first
// byte in memory goes out first. What the panel takes over one line (commands, addresses, a window) is written as the
// four lines too: a byte is one word, a bit a nibble, on line 0 — so nothing is switched between a command and pixels.
//   * a command — 0x02, 0x00 cmd 0x00, its data; pixels — 0x32, 0x00 0x3C 0x00 ("write on"), then RGB565 on four lines;
//   * CS — ours: low for the whole transfer, high once the state machine has run dry (its TXSTALL flag).
// The clock is the CPU's over 2 × a whole divider, at most 80 MHz: 75 at 150 MHz — a full frame is 8.8 ms of 16.9.
//
// The queue is the S3's: each band in its own buffer, the DMA's interrupt "all out" starts the next one; a free buffer is
// waited for on a semaphore. The frame's pace is the panel's TE line (GPIO16), as there.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <hardware/clocks.h>
#include <hardware/dma.h>
#include <hardware/irq.h>
#include <hardware/pio.h>

#define MAX_PX (HALO_ROWS * HALO_W)
#define MAX_BUFS 4
#define BUS_MAX 80000000  // the panel's clock at most: what the same panel takes on the ESP32-S3 boards
#define LCD_IRQ DMA_IRQ_2  // (0 and 1 — the core's libraries')

static const PIO pio = pio0;
static uint sm, prog_at;
static int dma_ch = -1;
static dma_channel_config dma_cfg;

struct Job {
  const uint16_t *buf;
  int bytes;
  bool win;
  uint16_t x0, x1, y0;
};
static uint16_t *bufs[MAX_BUFS];
static int nbufs, next_buf;
static Job jobs[MAX_BUFS];
static volatile int q_head, q_count, fly = -1;
static uint32_t fly_t;
static SemaphoreHandle_t free_sem;
static portMUX_TYPE q_mux = portMUX_INITIALIZER_UNLOCKED;
static int last_x = -1, last_w, last_y;  // the last band's window

// ---------- The bus ----------
// One byte over one line: its bits are the lowest ones of eight nibbles, the first bit in the top nibble
static inline __attribute__((always_inline)) uint32_t one_line(uint32_t b) {
  b = (b | b << 12) & 0x000F000F;
  b = (b | b << 6) & 0x03030303;
  return (b | b << 3) & 0x11111111;
}
static inline __attribute__((always_inline)) void put(uint32_t w) {
  while (pio_sm_is_tx_fifo_full(pio, sm)) tight_loop_contents();
  pio->txf[sm] = w;
}
static inline __attribute__((always_inline)) void finish() {  // the last word is on the wires: CS up
  const uint32_t stall = 1u << (PIO_FDEBUG_TXSTALL_LSB + sm);
  pio->fdebug = stall;
  while (!(pio->fdebug & stall)) tight_loop_contents();
  sio_hw->gpio_set = 1u << HALO_PIN_CS;
}
static inline __attribute__((always_inline)) void start(uint32_t op, uint32_t reg) {
  sio_hw->gpio_clr = 1u << HALO_PIN_CS;
  put(one_line(op)), put(0), put(one_line(reg)), put(0);
}

static void __not_in_flash_func(own_cmd)(uint8_t cmd, const uint8_t *data, int n) {
  start(0x02, cmd);
  for (int i = 0; i < n; i++) put(one_line(data[i]));
  finish();
}

static void __not_in_flash_func(kick)() {  // under q_mux: the bus is free — the queue's next band
  if (fly >= 0 || !q_count) return;
  const int i = q_head;
  const Job &j = jobs[i];
  if (j.win) {  // the window runs to the screen's bottom: the band under this one with the same columns needs none
    const uint8_t ca[4] = {(uint8_t)(j.x0 >> 8), (uint8_t)j.x0, (uint8_t)(j.x1 >> 8), (uint8_t)j.x1};
    const uint8_t ra[4] = {(uint8_t)(j.y0 >> 8), (uint8_t)j.y0, (uint8_t)((HALO_H - 1) >> 8), (uint8_t)(HALO_H - 1)};
    own_cmd(0x2A, ca, 4), own_cmd(0x2B, ra, 4), own_cmd(0x2C, nullptr, 0);
  }
  fly = i;
  fly_t = halo_trace_on ? trace_now() : 0;
  q_head = (i + 1) % nbufs, q_count = q_count - 1;
  start(0x32, 0x3C);
  dma_channel_hw_addr(dma_ch)->read_addr = (uintptr_t)j.buf;
  dma_channel_hw_addr(dma_ch)->al1_transfer_count_trig = j.bytes / 4;
}

static void __not_in_flash_func(dma_isr)() {
  if (!dma_irqn_get_channel_status(LCD_IRQ - DMA_IRQ_0, dma_ch)) return;
  dma_irqn_acknowledge_channel(LCD_IRQ - DMA_IRQ_0, dma_ch);
  bool freed = false;
  portENTER_CRITICAL_ISR(&q_mux);
  if (fly >= 0) {
    finish();  // (the DMA is done, up to nine words are still on their way out: ~1 µs)
    if (fly_t) trace_span(TR_DMA, fly_t, jobs[fly].y0);
    fly = -1, freed = true;
    kick();
  }
  portEXIT_CRITICAL_ISR(&q_mux);
  if (!freed) return;
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(free_sem, &woken);
  portYIELD_FROM_ISR(woken);
}

uint16_t *hd_buffer() {
  if (uxSemaphoreGetCount(free_sem) == 0) {
    const uint32_t t0 = trace_now();
    xSemaphoreTake(free_sem, portMAX_DELAY);
    trace_span(TR_BLIT_WAIT, t0);
  } else {
    xSemaphoreTake(free_sem, 0);
  }
  return bufs[next_buf];
}

void hd_send(int x0, int y, int w, int rows) {
  const bool cont = x0 == last_x && w == last_w && y == last_y;
  last_x = x0, last_w = w, last_y = y + rows;
  const uint16_t x = x0 + HALO_PANEL_X;
  const Job j = {bufs[next_buf], w * rows * 2, !cont, x, (uint16_t)(x + w - 1), (uint16_t)y};
  portENTER_CRITICAL(&q_mux);
  jobs[(q_head + q_count) % nbufs] = j;
  q_count = q_count + 1;
  kick();
  portEXIT_CRITICAL(&q_mux);
  next_buf = (next_buf + 1) % nbufs;
}

void hd_wait_idle() {
  for (int i = 0; i < nbufs; i++) xSemaphoreTake(free_sem, portMAX_DELAY);
  for (int i = 0; i < nbufs; i++) xSemaphoreGive(free_sem);
  last_x = -1;  // the next frame's first band — always with its window
}

static int hd_level = -1;  // the brightness set last (panel_regs)
void hd_set_brightness(uint8_t level) {
  hd_level = level;
  own_cmd(0x51, &level, 1);
}
void hd_raw_cmd(uint8_t cmd, int data) {
  const uint8_t d = data;
  own_cmd(cmd, &d, data >= 0 ? 1 : 0);
}
int hd_buffers() {
  return nbufs;
}
void hd_state(int *f, int *queued, int *free_bufs) {
  *f = fly, *queued = q_count, *free_bufs = free_sem ? (int)uxSemaphoreGetCount(free_sem) : -1;
}

static uint32_t bus_div() {
  const uint32_t half = clock_get_hz(clk_sys) / 2;
  return (half + BUS_MAX - 1) / BUS_MAX;
}
uint32_t hd_bus_hz() {
  return clock_get_hz(clk_sys) / 2 / bus_div();
}
void hd_clock() {
  pio_sm_set_clkdiv_int_frac8(pio, sm, bus_div(), 0);
}

// ---------- TE ----------
static volatile uint32_t te_rise, te_period, te_count, te_blank = 583, te_glitches;
static TaskHandle_t volatile te_waiter;
static portMUX_TYPE te_mux = portMUX_INITIALIZER_UNLOCKED;  // the pass's number and its time — as a pair

static void __not_in_flash_func(te_isr)() {
  const uint32_t ev = gpio_get_irq_event_mask(HALO_PIN_TE);
  if (!ev) return;
  gpio_acknowledge_irq(HALO_PIN_TE, ev);
  const uint32_t now = trace_now();
  if (gpio_get(HALO_PIN_TE)) {  // the pause between two passes begins
    if (te_rise && now - te_rise < 5000) {  // (a glitch on the line, not a pass: ports/s3_amoled175)
      te_glitches = te_glitches + 1;
      return;
    }
    if (halo_trace_on) halo_trace_put(TR_TE, now, 0, 0);
    portENTER_CRITICAL_ISR(&te_mux);
    if (te_rise && now - te_rise < 25000) te_period = now - te_rise;  // (neighbours only: not across a sleep)
    te_rise = now, te_count = te_count + 1;
    portEXIT_CRITICAL_ISR(&te_mux);
    TaskHandle_t w = te_waiter;
    if (w) {
      BaseType_t woken = pdFALSE;
      vTaskNotifyGiveFromISR(w, &woken);
      portYIELD_FROM_ISR(woken);
    }
  } else {  // the pass over the rows begins
    if (now - te_rise < 2000) te_blank = now - te_rise;
    if (halo_trace_on) halo_trace_put(TR_SCAN, now, 0, 0);
  }
}

bool hd_wait_te(uint32_t count, uint32_t timeout_ms) {
  te_waiter = xTaskGetCurrentTaskHandle();
  ulTaskNotifyTake(pdTRUE, 0);  // (old signals do not count — the counter does)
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
  return trace_now() - te_rise < 100000 ? te_period : 0;
}
uint32_t hd_te_rise() {
  return te_rise;
}
uint32_t hd_te_blank() {
  return te_blank;
}

// ---------- Start ----------
static void cmd1(uint8_t c, int data = -1) {
  hd_raw_cmd(c, data);
}

// The panel's settings: after its reset, and after Sleep Out, which brings its defaults back (seen on the ESP32-S3 2.06:
// its TE stayed off)
static void panel_regs() {
  cmd1(0xFE, 0x00), cmd1(0xC4, 0x80);  // SPI mode control
  cmd1(0x3A, 0x55);  // 16 bits a pixel
  cmd1(0x53, 0x20);  // the brightness by 0x51
  cmd1(0x63, 0xFF), cmd1(0x36, 0x00), cmd1(0x20), cmd1(0x58, 0x00);
  cmd1(0x35, 0x00);  // TE: high in the pause between two passes
  if (hd_level >= 0) cmd1(0x51, hd_level);
}

// Dark: Sleep In — the panel's converters, oscillator and scan stop, its memory keeps the picture (Display Off alone
// leaves them running). Back: Sleep Out no sooner than 120 ms after Sleep In, 5 ms before the next command
static uint32_t slpin_ms;
void hd_set_power(bool on) {
  if (!on) {
    if (slpin_ms) return;
    cmd1(0x28), cmd1(0x10);
    slpin_ms = millis() | 1;
    return;
  }
  if (slpin_ms) {
    const uint32_t gone = millis() - slpin_ms;
    if (gone < 125) delay(125 - gone);
    cmd1(0x11);
    delay(6);
    panel_regs();
    slpin_ms = 0;
  }
  cmd1(0x29);
}

bool hd_begin(int buffers, uint8_t brightness) {
  hc_stage(1);
  for (int p : {HALO_PIN_CS, HALO_PIN_RST, HALO_PIN_LCD_PWR, HALO_PIN_SD_CS}) {
    gpio_init(p);
    gpio_put(p, p != HALO_PIN_RST);  // (in reset till the bus is up)
    gpio_set_dir(p, GPIO_OUT);
  }
  // out pins, 4  side 0  /  nop  side 1
  static const uint16_t code[] = {(uint16_t)(pio_encode_out(pio_pins, 4) | pio_encode_sideset_opt(1, 0)),
                                  (uint16_t)(pio_encode_nop() | pio_encode_sideset_opt(1, 1))};
  static const pio_program_t prog = {.instructions = code, .length = 2, .origin = -1, .pio_version = 0, .used_gpio_ranges = 0};
  const int s = pio_claim_unused_sm(pio, false);
  if (s < 0 || !pio_can_add_program(pio, &prog)) return LOG("display: no PIO state machine\n"), false;
  sm = s, prog_at = pio_add_program(pio, &prog);
  pio_sm_config c = pio_get_default_sm_config();
  sm_config_set_wrap(&c, prog_at, prog_at + 1);
  sm_config_set_sideset(&c, 2, true, false);
  sm_config_set_sideset_pins(&c, HALO_PIN_SCLK);
  sm_config_set_out_pins(&c, HALO_PIN_SD0, 4);
  sm_config_set_out_shift(&c, false, true, 32);
  sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
  for (int p = HALO_PIN_SCLK; p <= HALO_PIN_SCLK + 4; p++) {
    pio_gpio_init(pio, p);
    gpio_set_drive_strength(p, GPIO_DRIVE_STRENGTH_8MA);
    gpio_set_slew_rate(p, GPIO_SLEW_RATE_FAST);
  }
  pio_sm_set_consecutive_pindirs(pio, sm, HALO_PIN_SCLK, 5, true);
  pio_sm_init(pio, sm, prog_at, &c);
  hd_clock();
  pio_sm_set_enabled(pio, sm, true);

  hc_stage(2);
  gpio_put(HALO_PIN_RST, 1);
  delay(10);
  gpio_put(HALO_PIN_RST, 0);
  delay(20);
  gpio_put(HALO_PIN_RST, 1);
  delay(120);
  cmd1(0x11);  // Sleep Out
  delay(120);
  panel_regs();

  hc_stage(3);
  nbufs = constrain(buffers, 2, MAX_BUFS);
  for (int i = 0; i < nbufs; i++)
    if (!(bufs[i] = (uint16_t *)calloc(MAX_PX, 2))) return LOG("display: no memory for the bands\n"), false;
  free_sem = xSemaphoreCreateCounting(nbufs, nbufs);
  dma_ch = dma_claim_unused_channel(false);
  if (dma_ch < 0) return LOG("display: no DMA channel\n"), false;
  dma_cfg = dma_channel_get_default_config(dma_ch);
  channel_config_set_transfer_data_size(&dma_cfg, DMA_SIZE_32);
  channel_config_set_bswap(&dma_cfg, true);  // (the first byte in memory — the word's top one)
  channel_config_set_dreq(&dma_cfg, pio_get_dreq(pio, sm, true));
  channel_config_set_high_priority(&dma_cfg, true);
  dma_channel_configure(dma_ch, &dma_cfg, &pio->txf[sm], nullptr, 0, false);
  dma_irqn_set_channel_enabled(LCD_IRQ - DMA_IRQ_0, dma_ch, true);
  irq_set_exclusive_handler(LCD_IRQ, dma_isr);
  irq_set_enabled(LCD_IRQ, true);

  for (int y = 0; y < HALO_H; y += HALO_ROWS) hd_buffer(), hd_send(0, y, HALO_W, min(HALO_ROWS, HALO_H - y));  // black
  hd_wait_idle();
  cmd1(0x29);  // Display On — black already
  hd_set_brightness(brightness);

  gpio_init(HALO_PIN_TE);
  gpio_add_raw_irq_handler(HALO_PIN_TE, te_isr);
  gpio_set_irq_enabled(HALO_PIN_TE, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
  irq_set_enabled(IO_IRQ_BANK0, true);
  LOG("display: CO5300 ok, bus %.1f MHz, %d buffers, PIO %d sm %d, DMA %d\n", hd_bus_hz() / 1e6f, nbufs, pio_get_index(pio),
      (int)sm, dma_ch);
  return true;
}

#endif  // HALO_BOARD_RP2350_AMOLED18
