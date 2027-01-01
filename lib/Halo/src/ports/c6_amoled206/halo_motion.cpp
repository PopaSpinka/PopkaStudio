// QMI8658, using the board's shared I2C bus. Motion is counted by polling;
// it does not wake the board. No interrupt pin or sleep policy is changed here.
#if defined(HALO_BOARD_C6AMOLED206)
#include "halo_c6.h"

namespace {
enum class Mode : uint8_t { Off, Motion, Steps, Live };
static HaloI2c imu;
static Mode mode = Mode::Off;
static bool ready, want_steps;
static int motion_mg;
static uint32_t steps_total, steps_chip, steps_ms, motion_total, motion_ms, live_ms;

static bool wr(uint8_t reg, uint8_t value) {
  return imu && halo_i2c_write(imu, reg, value);
}

static bool wait_reg(uint8_t reg, uint8_t mask, uint8_t value, int tries) {
  for (int i = 0; i < tries; ++i) {
    uint8_t v;
    if (!halo_i2c_read(imu, reg, &v, 1)) return false;
    if ((v & mask) == value) return true;
    delay(1);
  }
  return false;
}

// Both halves of the CTRL9 handshake must finish, including acknowledgement.
static bool command(uint8_t cmd) {
  if (!wr(0x0A, cmd)) return false;
  const bool done = wait_reg(0x2D, 0x80, 0x80, 20);
  const bool ack = wr(0x0A, 0);
  return ack && wait_reg(0x2D, 0x80, 0, 20) && done;
}

static bool cal(const uint8_t (&values)[8], uint8_t cmd) {
  for (int i = 0; i < 8; ++i)
    if (!wr(0x0B + i, values[i])) return false;
  return command(cmd);
}

static bool failed() {
  // Best effort only: a disconnected chip cannot be forced off. Never expose
  // unconfirmed data or keep polling a partially configured mode.
  wr(0x08, 0);
  wr(0x09, 0);
  mode = Mode::Off;
  ready = false;
  return false;
}

static bool probe() {
  if (!imu) imu = halo_i2c(0x6B);
  uint8_t who;
  if (!imu || !halo_i2c_read(imu, 0, &who, 1) || who != 0x05) return failed();
  if (ready) return true;
  if (!wr(0x60, 0xB0) || !wait_reg(0x4D, 0xFF, 0x80, 500)) return failed();
  ready = true;
  return true;
}

static bool steps_poll() {
  uint8_t b[3];
  // Rate-limit failed reads too, rather than hammering a missing device.
  steps_ms = millis();
  if (!halo_i2c_read(imu, 0x5A, b, 3)) return false;
  const uint32_t count = b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16;
  steps_total += (count - steps_chip) & 0xFFFFFFu;  // the hardware count wraps at 24 bits
  steps_chip = count;
  return true;
}

// No interrupts: CTRL1 leaves both pins high-Z. Disable all engines before
// leaving wake-on-motion (threshold zero, CTRL9 0x08), then select the new mode.
static bool quiet() {
  return wr(0x02, 0x40) && wr(0x08, 0) && wr(0x09, 0x80) &&
         wr(0x0B, 0) && command(0x08);
}

static bool rest() {
  if (!quiet() || !wr(0x06, 0)) return failed();
  if (want_steps) {
    // Datasheet pedometer windows at 62.5 Hz, ±8 g. Ten consecutive
    // steps to enter; entry steps included, count updated every step.
    const uint8_t ped1[8] = {62, 0, 0xCC, 0, 0x66, 0, 2, 1};
    const uint8_t ped2[8] = {250, 0, 25, 10, 0, 1, 2, 2};
    if (!wr(0x03, 0x27) || !cal(ped1, 0x0D) || !cal(ped2, 0x0D) ||
        !wr(0x08, 1) || !wr(0x09, 0x90)) return failed();
    steps_chip = 0;
    steps_ms = millis();
    mode = Mode::Steps;
  } else if (motion_mg) {
    // Low-power 128 Hz, ±8 g; skip the first 32 samples. STATUS1.bit2
    // is read-to-clear. No GPIO interrupt and no raise-to-wake claim.
    if (!wr(0x03, 0x2C) || !wr(0x0B, (uint8_t)motion_mg) ||
        !wr(0x0C, 0xA0) || !command(0x08) || !wr(0x08, 1)) return failed();
    uint8_t stale;
    if (!halo_i2c_read(imu, 0x2F, &stale, 1)) return failed();
    motion_ms = millis();
    mode = Mode::Motion;
  } else {
    mode = Mode::Off;
  }
  return true;
}
}  // namespace

bool halo_motion_begin(int mg) {
  if (mode == Mode::Steps && !steps_poll()) return failed();
  mode = Mode::Off;
  if (!probe()) return false;
  motion_mg = mg < 1 ? 1 : mg > 255 ? 255 : mg;
  return rest();
}

bool halo_steps_begin() {
  if (!motion_mg) return false;  // public API: motion_begin first
  if (mode == Mode::Steps) return true;
  if (mode == Mode::Live) {
    want_steps = true;  // start the pedometer when the screen releases IMU
    return true;
  }
  if (!probe()) return false;
  want_steps = true;
  return rest();
}

uint32_t halo_steps() {
  if (mode == Mode::Steps && (uint32_t)(millis() - steps_ms) >= 500) steps_poll();
  return steps_total;  // failed reads preserve the last confirmed count
}

uint32_t halo_motion_count() {
  return motion_total;
}

void hm_tick() {
  if (mode != Mode::Motion || (uint32_t)(millis() - motion_ms) < 250) return;
  motion_ms = millis();
  uint8_t status;
  if (halo_i2c_read(imu, 0x2F, &status, 1) && (status & 0x04)) ++motion_total;
}

bool halo_imu_begin() {
  if (mode == Mode::Live) return true;
  if (mode == Mode::Steps && !steps_poll()) return failed();
  mode = Mode::Off;
  if (!probe() || !quiet() || !wr(0x03, 0x25) || !wr(0x04, 0x55) ||
      !wr(0x06, 0x70) || !wr(0x08, 3)) return failed();
  // ±8 g, ±512 degrees/s, 224.2 Hz; gyro LPF ~30 Hz.
  live_ms = millis();
  mode = Mode::Live;
  return true;
}

bool halo_imu_read(HaloImu &out) {
  // Gyro startup: 150 ms plus three samples. Failure leaves out untouched.
  if (mode != Mode::Live || (uint32_t)(millis() - live_ms) < 170) return false;
  uint8_t b[14];
  if (!halo_i2c_read(imu, 0x33, b, sizeof b)) return false;
  int16_t v[6];
  for (int i = 0; i < 6; ++i) v[i] = (int16_t)(b[2 + 2 * i] | (uint16_t)b[3 + 2 * i] << 8);
  out.ax = v[0] * (1.0f / 4096);
  out.ay = v[1] * (1.0f / 4096);
  out.az = v[2] * (1.0f / 4096);
  out.gx = v[3] * (1.0f / 64);
  out.gy = v[4] * (1.0f / 64);
  out.gz = v[5] * (1.0f / 64);
  out.temp = (int8_t)b[1] + b[0] * (1.0f / 256);
  return true;
}

void halo_imu_end() {
  if (mode != Mode::Live) return;
  mode = Mode::Off;
  if (motion_mg || want_steps) {
    rest();
  } else if (!wr(0x08, 0) || !wr(0x09, 0)) {
    failed();
  }
}
#endif
