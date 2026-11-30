// The GUITION ESP32-4848S040 has no sound chip and no microphones: the speaker is not on the board and neither are the
// mics. A part of the contract without a driver answers "no", the way the browser port does (studio/engine/halo_web.cpp),
// so the interfaces simply do not offer it (Music, Recorder, Radio's sound).
#include <sdkconfig.h>
#if defined(HALO_BOARD_GUITION4848)  // this board's port: other boards build their own
#include "halo_guition.h"

static int audio_volume = 60;

bool halo_audio_begin(HaloAudioFill, int) {
  return false;  // no codec to open
}

void halo_audio_volume(int v) {
  audio_volume = v < 0 ? 0 : v > 100 ? 100 : v;
}

int halo_audio_get_volume() {
  return audio_volume;
}

int halo_mic_begin(int) {
  return 0;  // no microphones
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

#endif  // HALO_BOARD_GUITION4848
