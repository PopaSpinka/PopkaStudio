// The RP2350 board's sound: an ES8311 codec (I2C 0x18) with the speaker's amplifier (GPIO19) and one microphone — the
// ESP32-S3 1.8's (ports/s3_amoled175/halo_audio.cpp tells its registers), here on the second PIO.
//
// The bus: one state machine is a whole I2S master, both ways at once — 16 bits, two slots, 32 bits a frame, four of its
// cycles a bit; another makes MCLK, 256 a frame, from the same divider ÷ 4, started together: the codec is a slave of both.
// Each way has a DMA channel that never ends, going round a ring of 2048 frames (93 ms at 22 050 Hz): no interrupts, and a
// write to the flash (the settings: tens of ms with everything stopped) is not heard.
//
// The sound comes from the sketch: the audio task (core 0) asks fill(buf, n) for mono samples and keeps ~70 ms of them
// ahead of the DMA; fewer than n — silence. Silent for 150 ms (less at 27 kHz and up: 3840 frames) — the amplifier
// is off (no hiss); for 5 s, and no
// microphone — the bus stops and the codec sleeps till the next sound (a battery's few mA). The microphone: the same task
// takes what has come into its own ring, halo_mic_read — from there.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#include "halo_rp.h"

#include <hardware/clocks.h>
#include <hardware/dma.h>
#include <hardware/pio.h>

#define FRAMES 256        // a piece
#define RING 2048         // frames of a DMA ring (a power of two): a word each, the left slot in its top half
#define AHEAD 1536        // frames kept ahead of the speaker
#define MIC_RING 8192     // the sketch's samples: 0.37 s at 22 050 Hz (a power of two)
#define PARK_MS 5000

static const PIO pio = pio1;
static int sm_i2s = -1, sm_mclk = -1, dma_tx = -1, dma_rx = -1;
static uint at_i2s, at_mclk;
static uint32_t *tx_ring, *rx_ring;
static HaloI2c es;
static HaloAudioFill fill_cb;
static int rate;
static volatile int volume = 60;
static volatile bool vol_dirty, up, mic_want;
static bool mic_run;
static SemaphoreHandle_t mx;  // a start asked for by two tasks at once

static int16_t *mic_ring;
static volatile uint32_t ring_head;
static uint32_t ring_tail, mic_lost, rx_at;
static volatile float mic_level = -90;

// side-set: bit 0 — LRCK, bit 1 — BCLK. A bit: out with BCLK low, in with it high; LRCK turns a bit before its slot
#define SIDE(ws, bclk) pio_encode_sideset(2, (bclk) << 1 | (ws))
static const uint16_t I2S[] = {
    (uint16_t)(pio_encode_out(pio_pins, 1) | SIDE(0, 0)),       // 0: left, bits 15..1
    (uint16_t)(pio_encode_nop() | SIDE(0, 0)),
    (uint16_t)(pio_encode_in(pio_pins, 1) | SIDE(0, 1)),
    (uint16_t)(pio_encode_jmp_x_dec(0) | SIDE(0, 1)),
    (uint16_t)(pio_encode_out(pio_pins, 1) | SIDE(1, 0)),       // its last bit
    (uint16_t)(pio_encode_nop() | SIDE(1, 0)),
    (uint16_t)(pio_encode_in(pio_pins, 1) | SIDE(1, 1)),
    (uint16_t)(pio_encode_set(pio_x, 14) | SIDE(1, 1)),
    (uint16_t)(pio_encode_out(pio_pins, 1) | SIDE(1, 0)),       // 8: right, bits 15..1
    (uint16_t)(pio_encode_nop() | SIDE(1, 0)),
    (uint16_t)(pio_encode_in(pio_pins, 1) | SIDE(1, 1)),
    (uint16_t)(pio_encode_jmp_x_dec(8) | SIDE(1, 1)),
    (uint16_t)(pio_encode_out(pio_pins, 1) | SIDE(0, 0)),       // its last bit
    (uint16_t)(pio_encode_nop() | SIDE(0, 0)),
    (uint16_t)(pio_encode_in(pio_pins, 1) | SIDE(0, 1)),
    (uint16_t)(pio_encode_set(pio_x, 14) | SIDE(0, 1)),
};
static const uint16_t MCLK[] = {(uint16_t)pio_encode_set(pio_pins, 1), (uint16_t)pio_encode_set(pio_pins, 0)};
static const pio_program_t P_I2S = {.instructions = I2S, .length = 16, .origin = -1, .pio_version = 0, .used_gpio_ranges = 0};
static const pio_program_t P_MCLK = {.instructions = MCLK, .length = 2, .origin = -1, .pio_version = 0, .used_gpio_ranges = 0};

static void es_w(uint8_t r, uint8_t v) {
  halo_i2c_write(es, r, v);
}
static uint8_t es_r(uint8_t r) {
  uint8_t v = 0;
  halo_i2c_read(es, r, &v, 1);
  return v;
}
static uint8_t vol_reg(int v) {
  return v <= 0 ? 0 : (uint8_t)(v * 256 / 100 - 1);
}

void ha_clock() {  // MCLK's machine — 512 cycles a frame, the bus's — 128: four times its divider exactly
  if (sm_i2s < 0 || !rate) return;
  const uint32_t d = (uint32_t)(((uint64_t)clock_get_hz(clk_sys) * 256 / 512 + rate / 2) / rate);  // (in 1/256)
  pio_sm_set_clkdiv_int_frac8(pio, sm_mclk, d >> 8, d & 255);
  pio_sm_set_clkdiv_int_frac8(pio, sm_i2s, d >> 6, d << 2 & 255);
  pio_clkdiv_restart_sm_mask(pio, 1u << sm_mclk | 1u << sm_i2s);
}

static bool machines() {  // once: the pins, the programs, the channels
  if (sm_i2s >= 0) return true;
  tx_ring = (uint32_t *)memalign(RING * 4, RING * 4), rx_ring = (uint32_t *)memalign(RING * 4, RING * 4);
  dma_tx = dma_claim_unused_channel(false), dma_rx = dma_claim_unused_channel(false);
  const int a = pio_claim_unused_sm(pio, false), b = pio_claim_unused_sm(pio, false);
  if (!tx_ring || !rx_ring || dma_tx < 0 || dma_rx < 0 || a < 0 || b < 0 || !pio_can_add_program(pio, &P_I2S)) return false;
  at_i2s = pio_add_program(pio, &P_I2S), at_mclk = pio_add_program(pio, &P_MCLK);
  for (int p : {HALO_PIN_DOUT, HALO_PIN_DIN, HALO_PIN_MCLK, HALO_PIN_LRCK, HALO_PIN_BCLK}) pio_gpio_init(pio, p);
  pio_sm_config c = pio_get_default_sm_config();
  sm_config_set_wrap(&c, at_mclk, at_mclk + 1);
  sm_config_set_set_pins(&c, HALO_PIN_MCLK, 1);
  pio_sm_set_consecutive_pindirs(pio, b, HALO_PIN_MCLK, 1, true);
  pio_sm_init(pio, b, at_mclk, &c);
  c = pio_get_default_sm_config();
  sm_config_set_wrap(&c, at_i2s, at_i2s + 15);
  sm_config_set_sideset(&c, 2, false, false);
  sm_config_set_sideset_pins(&c, HALO_PIN_LRCK);
  sm_config_set_out_pins(&c, HALO_PIN_DOUT, 1);
  sm_config_set_in_pins(&c, HALO_PIN_DIN);
  sm_config_set_out_shift(&c, false, true, 32), sm_config_set_in_shift(&c, false, true, 32);
  pio_sm_set_consecutive_pindirs(pio, a, HALO_PIN_LRCK, 2, true);
  pio_sm_set_consecutive_pindirs(pio, a, HALO_PIN_DOUT, 1, true);
  pio_sm_set_consecutive_pindirs(pio, a, HALO_PIN_DIN, 1, false);
  pio_sm_init(pio, a, at_i2s, &c);
  sm_mclk = b, sm_i2s = a;
  return true;
}

static void bus_run() {
  const uint32_t both = 1u << sm_mclk | 1u << sm_i2s;
  memset(tx_ring, 0, RING * 4), memset(rx_ring, 0, RING * 4);
  pio_sm_clear_fifos(pio, sm_i2s), pio_sm_restart(pio, sm_i2s);
  pio_sm_exec(pio, sm_i2s, pio_encode_set(pio_x, 14) | SIDE(0, 1));
  pio_sm_exec(pio, sm_i2s, pio_encode_jmp(at_i2s) | SIDE(0, 1));
  ha_clock();
  const int bits = __builtin_ctz(RING * 4);
  dma_channel_config c = dma_channel_get_default_config(dma_tx);
  channel_config_set_dreq(&c, pio_get_dreq(pio, sm_i2s, true));
  channel_config_set_ring(&c, false, bits);
  dma_channel_configure(dma_tx, &c, &pio->txf[sm_i2s], tx_ring, dma_encode_endless_transfer_count(), true);
  c = dma_channel_get_default_config(dma_rx);
  channel_config_set_read_increment(&c, false), channel_config_set_write_increment(&c, true);
  channel_config_set_dreq(&c, pio_get_dreq(pio, sm_i2s, false));
  channel_config_set_ring(&c, true, bits);
  dma_channel_configure(dma_rx, &c, rx_ring, &pio->rxf[sm_i2s], dma_encode_endless_transfer_count(), true);
  rx_at = 0;
  pio_enable_sm_mask_in_sync(pio, both);
}
static void bus_stop() {
  pio_set_sm_mask_enabled(pio, 1u << sm_mclk | 1u << sm_i2s, false);
  dma_channel_abort(dma_tx), dma_channel_abort(dma_rx);
}

// The ADC. 0x11 is its bias, "internal use" in the datasheet; 0x7F is what Espressif's driver writes. With the chip's own 0x7C
// every band sent to the panel (four lines at 75 MHz) shifts the microphone's level, and a moving screen buzzes in a recording:
// 17 dB less with 0x7F — for 4 mA, so only while the microphone is on. The preamplifier at 15 dB, not at its most, 30: those
// last 15 make the sound 3 dB louder and the hiss 11. The volume (0x17) gives the 3 dB back
static void mic_codec(bool on) {
  if (on) es_w(0x11, 0x7F), es_w(0x14, 0x15), es_w(0x15, 0x40), es_w(0x16, 0x24), es_w(0x17, 0xC5);
  else es_w(0x17, 0x00), es_w(0x11, 0x7C);
}
static void codec_on() {  // (its MCLK runs already) the registers — ports/s3_amoled175/halo_audio.cpp
  es_w(0x00, 0x1F), es_w(0x00, 0x00), es_w(0x00, 0x80);
  es_w(0x01, 0x3F);
  es_w(0x06, es_r(0x06) & ~0x20);
  es_w(0x02, es_r(0x02) & 0x07);
  es_w(0x03, 0x10), es_w(0x04, 0x10), es_w(0x05, 0x00);
  es_w(0x06, (es_r(0x06) & 0xE0) | 0x03);
  es_w(0x07, es_r(0x07) & 0xC0), es_w(0x08, 0xFF);
  es_w(0x00, es_r(0x00) & 0xBF);
  es_w(0x09, 0x0C), es_w(0x0A, 0x0C);
  es_w(0x0D, 0x01), es_w(0x0E, 0x02), es_w(0x12, 0x00), es_w(0x13, 0x10);
  es_w(0x1C, 0x6A), es_w(0x37, 0x08);
  es_w(0x10, 0x13), es_w(0x11, 0x7C);  // the bias, as after a power-on (the chip keeps what the firmware before wrote)
  es_w(0x32, vol_reg(volume));
  if (mic_want) mic_codec(true);
}
static void codec_off() {  // its own standby (es8311_suspend of Espressif's driver)
  static const uint8_t R[][2] = {{0x32, 0x00}, {0x17, 0x00}, {0x0E, 0xFF}, {0x12, 0x02}, {0x14, 0x00}, {0x0D, 0xFA}, {0x15, 0x00},
                                 {0x02, 0x10}, {0x00, 0x00}, {0x00, 0x1F}, {0x01, 0x30}, {0x01, 0x00}, {0x45, 0x00}, {0x0D, 0xFC}, {0x02, 0x00}};
  for (auto &r : R) es_w(r[0], r[1]);
}

static void bus_up() {
  if (up) return;
  bus_run();
  delay(2);
  codec_on();
  up = true;
}
static void bus_park() {
  if (!up) return;
  up = false;
  gpio_put(HALO_PIN_PA, 0);
  codec_off();
  bus_stop();
}

static void mic_pull() {  // what the DMA has brought since the last look
  const uint32_t now = ((uint32_t *)dma_channel_hw_addr(dma_rx)->write_addr - rx_ring) & (RING - 1);
  const int n = (now - rx_at) & (RING - 1);
  if (!n) return;
  uint32_t h = ring_head;
  float s = 0;
  for (int i = 0; i < n; i++, rx_at = (rx_at + 1) & (RING - 1)) {
    const int16_t v = (int16_t)(rx_ring[rx_at] >> 16);  // (both slots carry the one microphone)
    mic_ring[h++ & (MIC_RING - 1)] = v;
    s += (float)v * v;
  }
  mic_level = s > 0 ? fmaxf(-90, 10 * log10f(s / n) - 90.309f) : -90;
  __atomic_store_n(&ring_head, h, __ATOMIC_RELEASE);
}

static void audio_task(void *) {
  static int16_t mono[FRAMES];
  bool pa = false;
  uint32_t wr = 0, quiet_ms = millis();
  int silent = RING * 2;  // frames of silence in a row, the ring's own zeros too
  for (;;) {
    if (up && vol_dirty) vol_dirty = false, es_w(0x32, vol_reg(volume));
    if (mic_want != mic_run) {
      mic_run = mic_want;
      if (mic_run) {
        bus_up();
        mic_codec(true);
        rx_at = ((uint32_t *)dma_channel_hw_addr(dma_rx)->write_addr - rx_ring) & (RING - 1);
      } else {
        mic_codec(false), quiet_ms = millis();
      }
    }
    if (mic_run) mic_pull();
    if (up) {
      const uint32_t rd = ((uint32_t *)dma_channel_hw_addr(dma_tx)->read_addr - tx_ring) & (RING - 1);
      if (silent >= RING * 2) wr = (rd + FRAMES) & (RING - 1);  // (nothing of ours in the ring: from just ahead of it)
      else if (((wr - rd) & (RING - 1)) > AHEAD) {
        vTaskDelay(pdMS_TO_TICKS(4));
        continue;
      }
    }
    const int n = fill_cb ? fill_cb(mono, FRAMES) : 0;
    if (n <= 0) {
      if (pa && silent > min(rate * 15 / 100, RING * 2 - FRAMES)) gpio_put(HALO_PIN_PA, 0), pa = false;
      if (silent >= RING * 2) {  // the ring is all zeros: nothing to do till there is a sound
        if (up && !mic_run && millis() - quiet_ms > PARK_MS) bus_park();
        vTaskDelay(pdMS_TO_TICKS(10));
        continue;
      }
      silent += FRAMES, quiet_ms = millis();
    } else {
      if (!up) {
        bus_up();
        wr = (((uint32_t *)dma_channel_hw_addr(dma_tx)->read_addr - tx_ring) + FRAMES) & (RING - 1);
      }
      silent = 0;
      if (!pa) gpio_put(HALO_PIN_PA, 1), pa = true;
    }
    for (int i = 0; i < FRAMES; i++, wr = (wr + 1) & (RING - 1)) {
      const uint16_t v = i < n ? mono[i] : 0;
      tx_ring[wr] = (uint32_t)v << 16 | v;
    }
  }
}

static bool audio_start(HaloAudioFill fill, int sample_rate) {
  static bool started;
  if (!mx) return false;
  xSemaphoreTake(mx, portMAX_DELAY);
  bool ok = started;
  if (started) {
    if (!fill_cb) fill_cb = fill;
    if (sample_rate != rate) LOG("audio: already running at %d Hz, not %d\n", rate, sample_rate);
  } else if (!(es = halo_i2c(0x18))) {
    LOG("audio: ES8311 NOT FOUND\n");
  } else if (!machines()) {
    LOG("audio: no memory, PIO or DMA for it\n");
  } else {
    rate = sample_rate, fill_cb = fill;
    ok = started = xTaskCreatePinnedToCore(audio_task, "audio", 3072, nullptr, 11, nullptr, 0) == pdPASS;
    LOG("audio: ES8311 ok, %d Hz\n", rate);
  }
  xSemaphoreGive(mx);
  return ok;
}

void ha_begin() {
  mx = xSemaphoreCreateMutex();
  gpio_init(HALO_PIN_PA);
  gpio_put(HALO_PIN_PA, 0);
  gpio_set_dir(HALO_PIN_PA, GPIO_OUT);
  if ((es = halo_i2c(0x18))) codec_off();  // (it may be up from the firmware before)
  halo_command("audio", [](const char *) {
    LOG("audio: %s, %d Hz, volume %d, microphone %s (%.1f dB)\n", !rate ? "never started" : up ? "on" : "off (idle)", rate, volume,
        mic_want ? "on" : "off", mic_want ? mic_level : -90.0f);
  });
}
bool ha_busy() {  // the bus runs: a real sleep would cut it
  return up;
}

bool halo_audio_begin(HaloAudioFill fill, int sample_rate) {
  return audio_start(fill, sample_rate);
}
void halo_audio_volume(int v) {
  volume = constrain(v, 0, 100), vol_dirty = true;
}
int halo_audio_get_volume() {
  return volume;
}

int halo_mic_begin(int sample_rate) {
  if (mic_want) return rate;
  if (!mic_ring) mic_ring = (int16_t *)malloc(MIC_RING * 2);
  if (!mic_ring) return LOG("mic: no memory for its ring\n"), 0;
  if (!audio_start(nullptr, sample_rate)) return 0;
  ring_tail = __atomic_load_n(&ring_head, __ATOMIC_ACQUIRE), mic_lost = 0, mic_level = -90;
  mic_want = true;  // (the audio task turns it on: within 10 ms)
  halo_stay_awake(true);
  LOG("mic: ES8311 ok, %d Hz\n", rate);
  return rate;
}
int halo_mic_read(int16_t *mono, int n) {
  if (!mic_want || n <= 0) return 0;
  const uint32_t h = __atomic_load_n(&ring_head, __ATOMIC_ACQUIRE), most = MIC_RING - RING;
  if (h - ring_tail > most) mic_lost += h - ring_tail - most, ring_tail = h - most;  // (read too late: the old goes)
  const int k = (int)min((uint32_t)n, h - ring_tail);
  for (int i = 0; i < k; i++) mono[i] = mic_ring[(ring_tail + i) & (MIC_RING - 1)];
  return ring_tail += k, k;
}
float halo_mic_db() {
  return mic_want ? mic_level : -90;
}
void halo_mic_db2(float &mic1, float &mic2) {
  mic1 = mic2 = halo_mic_db();
}
void halo_mic_end() {
  if (!mic_want) return;
  mic_want = false;
  halo_stay_awake(false);
  LOG("mic: off%s\n", mic_lost ? " (some samples were read too late)" : "");
}

#endif  // HALO_BOARD_RP2350_AMOLED18
