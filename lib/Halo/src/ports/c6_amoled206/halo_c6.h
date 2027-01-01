// Private contract of the C6 AMOLED 2.06 port. Each driver owns its GPIOs.
#pragma once

#include "halo_internal.h"
#include "../esp32_common/halo_esp32.h"

// Display: coordinates are logical, without the panel's column offset.
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();
void hd_send(int x0, int y, int w, int rows);
void hd_wait_idle();
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);
void hd_te_snapshot(uint32_t *count, uint32_t *rise);
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();
void hd_set_brightness(uint8_t level);
void hd_set_power(bool on);
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);
void hd_regs(char *out, int n);

// System, clock and motion. The system owns the shared I²C bus.
void hs_begin(bool touch);
void hr_begin();
void hr_tick();
void hp_frame_end();
void hm_tick();
