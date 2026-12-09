// JC3636W518: audio is not ported yet. The board has a PCM5100A I2S DAC (BCLK 18, LRCK 16, DOUT 17, MCLK 21) and
// a MUTE pin on GPIO48 (active low for output), but no hardware volume codec and no microphone.
//
// Until software-scaled I2S output is implemented, audio/mic calls report unavailable (matching halo_web.cpp), and
// board.h defines HALO_NO_SPEAKER so apps use visual alerts.
#include <sdkconfig.h>
#if defined(HALO_BOARD_JC3636)  // this board's port: other boards build their own
#include "halo_jc3636.h"

static int audio_volume = 60;

bool halo_audio_begin(HaloAudioFill, int) {
  return false;  // PCM5100A DAC present on PCB, driver not implemented yet
}

void halo_audio_volume(int v) {
  audio_volume = v < 0 ? 0 : v > 100 ? 100 : v;
}

int halo_audio_get_volume() {
  return audio_volume;
}

int halo_mic_begin(int) {
  return 0;  // no microphone on this board
}

int halo_mic_read(int16_t *, int) {
  return 0;
}

float halo_mic_db() {
  return -90;
}

void halo_mic_db2(float &mic1, float &mic2) {
  mic1 = mic2 = -90;
}

void halo_mic_end() {}

#endif  // HALO_BOARD_JC3636
