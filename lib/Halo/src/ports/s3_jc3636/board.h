// GUITION JC3636W518: ESP32-S3R8 (16 MB flash, 8 MB PSRAM), a 1.85″ 360 × 360 round IPS panel (ST77916) on the quad SPI
// bus, CST816S touch, a PWM backlight, a PCM5100A audio DAC and a microSD slot. The numbers every part of Halo needs to
// know about this board.
//
// Unlike every other QSPI board here, this panel's TE line is NOT wired to the processor: the net exists on the panel's
// FPC and is labelled on the schematic's MCU sheet, but it joins no GPIO (the only signal stub there without one). So
// frames go out free-running, with no tearing-effect synchronisation — see halo_jc3636_display.cpp.
#pragma once

#define HALO_W 360
#define HALO_H 360
#define HALO_ROWS 16                                  // rows in a band
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_HOT IRAM_ATTR __attribute__((noinline))  // hot drawing code — in internal memory
// A pixel in memory: the panel takes the high byte first. Measured on the board, not assumed — a 0xFFE0 (yellow) written
// as is comes out pink, which is 0xE0FF read as RGB565.
#define HALO_PX(c) __builtin_bswap16(c)
#define HALO_CPU_MHZ 240
#define HALO_TLS __thread
#define HALO_ROUND 1  // the screen is a circle: nothing outside it is drawn
// The panel's TE is not wired to any GPIO on this board, so the frame engine has no scan to lay its bands against: it
// runs free (halo_jc3636_frame.cpp drops the lead/chase choice). Measured on the board: no tearing on a moving edge.
#define HALO_NO_TE 1

// Port supports screen rotation: Display settings shows the flip button. Verified on hardware for 0° and 180°.
#define HALO_HAS_ROTATE 1
// The panel's active area is shifted vertically by 2 px relative to controller RAM. In upright orientation those rows
// sit behind the bezel, but when flipped 180° they enter the visible area with stale pixels. Measured on hardware via
// the `gap` command (the stripe disappears at 2).
#define HALO_PANEL_GAP 2


// Navigation gesture distance and fling threshold. 60% of 466 px feels overly long on a 1.85" 360 px circle, so
// scale down to 33% of height and scale the fling threshold proportionally with screen width.
#define HALO_NAV_TRAVEL (HALO_H * 0.33f)
#define HALO_NAV_FLING (700.0f * HALO_W / 466.0f)

// The microSD slot: SD_MMC, four data lines. Its CS is the card's D3, driven by the peripheral — no separate pin.
#define HALO_SD_MMC 1
#define HALO_SD_CLK 3
#define HALO_SD_CMD 4
#define HALO_SD_D0 2
#define HALO_SD_CS -1

// The audio DAC (PCM5100A) is on I2S, but it has no codec to set a volume on and no microphone at all: sound is not
// ported yet, so halo_audio_begin says no and an app's alert is the screen's only.
#define HALO_NO_SPEAKER 1
