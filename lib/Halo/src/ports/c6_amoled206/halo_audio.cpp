// C6: ES8311 speaker + ES7210 microphones, one full-duplex I2S0.
// First caller chooses 16..48 kHz. Both directions are initialized together:
// adding the microphone later must not re-route MCLK underneath the DAC.
// DMA: 3 * 128 stereo frames per direction (3 KiB total), mono ring: 4 KiB
// internal RAM (~128 ms at 16 kHz, oldest samples dropped on overflow).
// No PSRAM, no I2S1. The task and DMA remain allocated after a successful start.
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"

#include <driver/gpio.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <math.h>

namespace {
constexpr gpio_num_t MCLK = GPIO_NUM_19, BCLK = GPIO_NUM_20, DIN = GPIO_NUM_21;
constexpr gpio_num_t WS = GPIO_NUM_22, DOUT = GPIO_NUM_23, PA = GPIO_NUM_6;
constexpr int FRAMES = 128, RING = 2048;
static SemaphoreHandle_t mutex;
static portMUX_TYPE init_mux = portMUX_INITIALIZER_UNLOCKED;
static i2s_chan_handle_t tx, rx;
static bool tx_on, mic_on, speaker_on, task_started, pa_initialized;
static HaloI2c dac, adc;
static HaloAudioFill fill_cb;
static int rate, volume = 60;
static bool volume_dirty;
static int16_t *ring;
static unsigned head, tail;
static float level = -90, level1 = -90, level2 = -90;
static int16_t mono[FRAMES], stereo[FRAMES * 2], input[FRAMES * 2];

// All shared state, codec traffic and channel lifetime are protected by mutex.
// Never hold it across the user's fill callback (which may itself call Halo).
static bool lock(TickType_t wait = pdMS_TO_TICKS(1000)) {
  portENTER_CRITICAL(&init_mux);
  bool missing = !mutex;
  portEXIT_CRITICAL(&init_mux);
  if (missing) {
    SemaphoreHandle_t m = xSemaphoreCreateMutex();
    portENTER_CRITICAL(&init_mux);
    if (!mutex) mutex = m, m = nullptr;
    portEXIT_CRITICAL(&init_mux);
    if (m) vSemaphoreDelete(m);
  }
  if (!mutex) {
    // Even the synchronization allocation can fail on a small internal heap.
    gpio_set_level(PA, 0);
    gpio_set_direction(PA, GPIO_MODE_OUTPUT);
    return false;
  }
  if (xSemaphoreTake(mutex, wait) != pdTRUE) return false;
  if (!pa_initialized) {
    gpio_set_level(PA, 0);
    gpio_set_direction(PA, GPIO_MODE_OUTPUT);
    pa_initialized = true;
  }
  return true;
}
static void unlock() { xSemaphoreGive(mutex); }
static void pa_off() { gpio_set_level(PA, 0); }
static uint8_t volume_reg() { return volume ? uint8_t(volume * 256 / 100 - 1) : 0; }
static bool writes(HaloI2c device, const uint8_t (*regs)[2], unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    if (!halo_i2c_write(device, regs[i][0], regs[i][1])) return false;
  return true;
}
static bool update(HaloI2c device, uint8_t reg, uint8_t mask, uint8_t bits) {
  uint8_t value;
  return halo_i2c_read(device, reg, &value, 1) &&
         halo_i2c_write(device, reg, (value & mask) | bits);
}
static void dac_off() {
  pa_off();
  if (dac) {
    // Best effort on a failed I2C bus; PA is already physically disabled.
    halo_i2c_write(dac, 0x32, 0);
    halo_i2c_write(dac, 0x0E, 0xFF);
    halo_i2c_write(dac, 0x0D, 0xFC);
  }
  speaker_on = false;
}
static void adc_off() {
  if (adc) {
    for (int i = 0; i < 4; ++i) halo_i2c_write(adc, 0x47 + i, 0xFF);
    halo_i2c_write(adc, 0x4B, 0xFF);
    halo_i2c_write(adc, 0x4C, 0xFF);
    halo_i2c_write(adc, 0x01, 0x7F);
    halo_i2c_write(adc, 0x06, 0x07);
  }
}
// ES8311 slave, MCLK = 256*fs, 16-bit Philips I2S. Register sequence follows
// the existing Halo ES8311 driver; no dependency on its S3 implementation.
static bool dac_on() {
  static const uint8_t reset[][2] = {{0x00, 0x1F}, {0x00, 0x00}, {0x00, 0x80}, {0x01, 0x3F}};
  static const uint8_t clocks[][2] = {{0x03, 0x10}, {0x04, 0x10}, {0x05, 0x00}};
  static const uint8_t power[][2] = {
      {0x08, 0xFF}, {0x09, 0x0C}, {0x0A, 0x0C}, {0x0D, 0x01}, {0x0E, 0x02},
      {0x12, 0x00}, {0x13, 0x10}, {0x1C, 0x6A}, {0x37, 0x08}};
  return writes(dac, reset, sizeof(reset) / 2) &&
         update(dac, 0x06, 0xDF, 0) && update(dac, 0x02, 0x07, 0) &&
         writes(dac, clocks, sizeof(clocks) / 2) &&
         update(dac, 0x06, 0xE0, 0x03) && update(dac, 0x07, 0xC0, 0) &&
         update(dac, 0x00, 0xBF, 0) && writes(dac, power, sizeof(power) / 2) &&
         halo_i2c_write(dac, 0x32, volume_reg());
}
static bool adc_on() {
  // Slave, MCLK=256*fs, 16-bit stereo: ADC1/2 on SDOUT1, PGA 30 dB.
  static const uint8_t regs[][2] = {
      {0x00, 0xFF}, {0x00, 0x41}, {0x01, 0x1F}, {0x09, 0x30}, {0x0A, 0x30},
      {0x40, 0xC3}, {0x41, 0x70}, {0x42, 0x70}, {0x07, 0x20}, {0x02, 0xC1},
      {0x04, 0x01}, {0x05, 0x00}, {0x4B, 0x00}, {0x4C, 0x00}, {0x01, 0x00}};
  if (!writes(adc, regs, sizeof(regs) / 2)) return false;
  for (int i = 0; i < 4; ++i)
    if (!update(adc, 0x43 + i, 0xE0, 0x1A)) return false;
  if (!update(adc, 0x11, 0x1C, 0x60) || !halo_i2c_write(adc, 0x12, 0) ||
      !halo_i2c_write(adc, 0x06, 0)) return false;
  for (int i = 0; i < 4; ++i)
    if (!halo_i2c_write(adc, 0x47 + i, 0)) return false;
  return true;
}
static void bus_free() {
  pa_off();
  if (tx_on) i2s_channel_disable(tx);
  tx_on = false;
  if (rx) i2s_del_channel(rx);
  if (tx) i2s_del_channel(tx);
  tx = rx = nullptr;
  rate = 0;
}
static void mic_stop() {
  if (mic_on) {
    i2s_channel_disable(rx);
    mic_on = false;
    halo_stay_awake(false);
  }
  adc_off();
  head = tail = 0;
  level = level1 = level2 = -90;
}
static float db(float energy, int n) {
  return energy > 0 ? fmaxf(-90, fminf(0, 10 * log10f(energy / n) - 90.309f)) : -90;
}
static void mic_pull() {
  // Bound work on the single C6 core even if the reader falls behind.
  for (int block = 0; block < 3; ++block) {
    size_t got = 0;
    esp_err_t err = i2s_channel_read(rx, input, sizeof(input), &got, 0);
    if (err != ESP_OK && err != ESP_ERR_TIMEOUT) { mic_stop(); return; }
    const int n = got / (2 * sizeof(int16_t));
    if (!n) return;
    float sum = 0, sum1 = 0, sum2 = 0;
    for (int i = 0; i < n; ++i) {
      const int l = input[2 * i], r = input[2 * i + 1];
      const int16_t v = (l + r) / 2;
      sum += float(v) * v, sum1 += float(l) * l, sum2 += float(r) * r;
      if (head - tail == RING) ++tail;  // discard oldest, under the same mutex as read
      ring[head++ & (RING - 1)] = v;
    }
    level = db(sum, n), level1 = db(sum1, n), level2 = db(sum2, n);
    if (got < sizeof(input)) return;
  }
}
static void audio_task(void *) {
  TickType_t last_sound = xTaskGetTickCount();
  for (;;) {
    HaloAudioFill cb = nullptr;
    if (lock()) { cb = fill_cb; unlock(); }
    int n = cb ? cb(mono, FRAMES) : 0;
    if (n < 0) n = 0;
    if (n > FRAMES) n = FRAMES;
    bool wrote = false;
    if (lock()) {
      if (mic_on) mic_pull();
      if (speaker_on && volume_dirty) {
        volume_dirty = false;
        if (!halo_i2c_write(dac, 0x32, volume_reg())) { dac_off(); fill_cb = nullptr; }
      }
      if (tx_on && speaker_on) {
        bool audible = false;
        for (int i = 0; i < FRAMES; ++i) {
          const int16_t v = i < n ? mono[i] : 0;
          stereo[2 * i] = stereo[2 * i + 1] = v;
          audible |= v != 0;
        }
        if (audible && volume) {
          last_sound = xTaskGetTickCount();
          gpio_set_level(PA, 1);
        } else if (!volume || xTaskGetTickCount() - last_sound >= pdMS_TO_TICKS(150)) pa_off();
        size_t sent = 0;
        // IDF i2s_channel_write takes milliseconds, NOT FreeRTOS ticks.
        esp_err_t err = i2s_channel_write(tx, stereo, sizeof(stereo), &sent, 30);
        wrote = err == ESP_OK && sent == sizeof(stereo);
        if (!wrote) { dac_off(); fill_cb = nullptr; }
      }
      unlock();
    }
    // Yield even after a successful write: the initial empty DMA can accept
    // several blocks without blocking, and C6 has no second application core.
    const TickType_t pause = pdMS_TO_TICKS(wrote ? 1 : 5);
    vTaskDelay(pause ? pause : 1);
  }
}
static bool bus_start(int requested) {
  if (tx) return true;
  gpio_set_level(PA, 0);
  gpio_set_direction(PA, GPIO_MODE_OUTPUT);
  if (requested < 16000 || requested > 48000) return false;
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  cc.dma_desc_num = 3;
  cc.dma_frame_num = FRAMES;
  cc.auto_clear = true;
  if (i2s_new_channel(&cc, &tx, &rx) != ESP_OK) { bus_free(); return false; }
  i2s_std_config_t sc = {};
  sc.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG((uint32_t)requested);
  sc.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  sc.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  sc.gpio_cfg.mclk = MCLK, sc.gpio_cfg.bclk = BCLK, sc.gpio_cfg.ws = WS;
  sc.gpio_cfg.dout = DOUT, sc.gpio_cfg.din = DIN;
  if (i2s_channel_init_std_mode(tx, &sc) != ESP_OK ||
      i2s_channel_init_std_mode(rx, &sc) != ESP_OK ||
      i2s_channel_enable(tx) != ESP_OK) { bus_free(); return false; }
  tx_on = true;
  rate = requested;
  if (!task_started) {
    if (xTaskCreate(audio_task, "halo_audio", 3072, nullptr, 5, nullptr) != pdPASS) {
      bus_free();
      return false;
    }
    task_started = true;
  }
  return true;
}
}  // namespace

bool halo_audio_begin(HaloAudioFill fill, int sample_rate) {
  if (!lock()) return false;
  bool fresh = !tx;
  if (speaker_on) { if (!fill_cb) fill_cb = fill; unlock(); return true; }
  if (!dac) dac = halo_i2c(0x18);
  bool ok = dac && bus_start(sample_rate) && dac_on();
  if (ok) speaker_on = true, fill_cb = fill, volume_dirty = false;
  else {
    dac_off();
    if (fresh) bus_free();
  }
  unlock();
  return ok;
}
void halo_audio_volume(int v) {
  if (!lock()) return;
  volume = v < 0 ? 0 : v > 100 ? 100 : v;
  volume_dirty = true;
  if (!volume) pa_off();
  unlock();
}
int halo_audio_get_volume() {
  if (!lock()) return 0;
  int v = volume;
  unlock();
  return v;
}
int halo_mic_begin(int sample_rate) {
  if (!lock()) return 0;
  if (mic_on) { int r = rate; unlock(); return r; }
  const bool fresh = !tx;
  if (!adc) adc = halo_i2c(0x40);
  if (adc && !ring)
    ring = (int16_t *)heap_caps_malloc(RING * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  bool ok = adc && ring && bus_start(sample_rate) && adc_on();
  if (ok) ok = i2s_channel_enable(rx) == ESP_OK;
  if (ok) {
    head = tail = 0;
    level = level1 = level2 = -90;
    mic_on = true;
    halo_stay_awake(true);
  } else {
    adc_off();
    if (fresh) bus_free();
    heap_caps_free(ring);
    ring = nullptr;
  }
  int result = ok ? rate : 0;
  unlock();
  return result;
}
int halo_mic_read(int16_t *out, int n) {
  if (!out || n <= 0 || !lock(0)) return 0;
  int count = 0;
  if (mic_on) {
    const unsigned available = head - tail;
    count = (unsigned)n < available ? n : (int)available;
    for (int i = 0; i < count; ++i) out[i] = ring[tail++ & (RING - 1)];
  }
  unlock();
  return count;
}
float halo_mic_db() {
  if (!lock()) return -90;
  float v = mic_on ? level : -90;
  unlock();
  return v;
}
void halo_mic_db2(float &a, float &b) {
  a = b = -90;
  if (!lock()) return;
  if (mic_on) a = level1, b = level2;
  unlock();
}
void halo_mic_end() {
  if (!lock()) return;
  if (mic_on) mic_stop();
  heap_caps_free(ring);
  ring = nullptr;
  unlock();
}
#endif  // HALO_BOARD_C6AMOLED206
