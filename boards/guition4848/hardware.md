# GUITION ESP32-4848S040 — what the port is built on

A 4″ square panel from GUITION (also sold as Jingcai `ESP32-4848S040C_I`): ESP32-S3, 16 MB flash, 8 MB PSRAM, a
480 × 480 ST7701 IPS panel on a 16-bit RGB bus, GT911 touch, USB through a CH340 bridge. Port: `lib/Halo/src/ports/
s3_guition4848/`; passport: `boards/guition4848/board.json`.

The display code is the Waveshare 4B's (`ports/s3_lcd4b/`): the same panel controller and the same way of feeding it —
a frame buffer in PSRAM, two 16-row bounce buffers in internal memory, the LCD's DMA filled by a GDMA pair.
What differs is the wiring, the panel's init table and the brightness range.

## Pins

| What | GPIO |
|---|---|
| Panel 3-wire SPI — CS / SCK / MOSI | 39 / 48 / 47 (shared with the microSD card's SPI) |
| RGB — DE / VSYNC / HSYNC / PCLK | 18 / 17 / 16 / 21 |
| RGB data, B0-B4 | 4, 5, 6, 7, 15 |
| RGB data, G0-G5 | 8, 20, 3, 46, 9, 10 |
| RGB data, R0-R4 | 11, 12, 13, 14, 0 |
| Backlight (PWM, 150 Hz, 10 bits, high — lit) | 38 |
| Touch I2C — SDA / SCL (GT911 at 0x5D, else 0x14) | 19 / 45 |
| BOOT button | 0 |
| microSD — SCK / MISO / MOSI / CS | 48 / 41 / 47 / 42 |

There is no reset line to the panel and none to the touch chip; the panel is reset by a software command (0x01) and the
touch chip answers at the address its straps picked at power-up. No expander, no power chip, no battery, no codec: the
board runs from USB, and Music, Recorder and the radio's sound answer "no" (a part of the contract without a driver).

## The panel's table

The ST7701 type-9 sequence, as the board's own firmware (HomeTiles) drives it — read back from the running board's
flash and reproduced in `halo_guition_display.cpp`: bank 0 with `CD = 0x00`, `C2 = 31 05`, `3A = 60` (RGB666 over the
16-bit bus). Some panel revisions of this family want `CD = 0x08`; if a board stays dark after this port works, that
byte is the first to try.

## Timing

The porches are the board's own: 548 × 518 clocks a frame (hsync 8/50/10, vsync 8/20/10). At 16 MHz of the 160 MHz
source that is 56.4 Hz — Halo measures the pass period itself, so the frame pacing follows whatever the panel is given.

Brightness: the backlight driver is dark below raw 39 of 255 (the board's firmware found the same limit), so levels are
stretched onto 39…255 and 0 still means off.

## USB

The board's USB-C goes through a CH340 (VID:PID `1A86:7523`), not the chip's own USB — GPIO19/20 carry the touch's I2C
instead. `studio.py`'s `usb_ports()` therefore accepts WCH bridges too, not only Espressif's native USB (`303A:…`).

The page's engine (`studio/web/build/guition4848/`) is the 4B's build: the same 480 × 480 square geometry and the same
`HALO_COMPACT`/`HALO_SQUARE` layouts, so the preview is the board's own picture. Rebuild it with `em++` for a byte-exact
engine of its own: `studio/engine/build.sh guition4848 build/guition4848 square HALO_BOARD_GUITION4848`.
