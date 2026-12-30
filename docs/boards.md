# Boards

[Main page](../README.md) · [Русский](boards.ru.md)

You pick the board when you create a project, and each project is for one board. The studio offers only what that board can show and do.

| Board | Battery | Sound | Motion sensor | Load over Wi‑Fi | iPhone app | PopkaMaps |
| --- | :-: | :-: | :-: | :-: | :-: | :-: |
| [AMOLED 1.75C](#waveshare-amoled-175c) | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| [AMOLED 1.75, ‑B, ‑G](#waveshare-amoled-175-175-b-and-175-g) | ✓ | ✓ | ✓ | | ✓ | ✓ |
| [AMOLED 2.06](#waveshare-amoled-206) | ✓ | ✓ | ✓ | ✓ | ✓ | |
| [AMOLED 1.8 V2](#waveshare-amoled-18-v2) | ✓ | ✓ | ✓ | | | |
| [RP2350 AMOLED 1.8 V2](#waveshare-rp2350-amoled-18-v2) | ✓ | ✓ | ✓ | | | |
| [AMOLED 1.43C](#waveshare-amoled-143c) | ✓ | ✓ | | | | |
| [LCD 1.83](#waveshare-lcd-183) | ✓ | ✓ | ✓ | | | |
| [LCD 1.85B](#waveshare-lcd-185b) | ✓ | ✓ | ✓ | ✓ | | |
| [LCD 1.47](#waveshare-lcd-147) | | | | | | |
| [ESP32-S3-GEEK](#waveshare-esp32-s3-geek) | | | | | | |
| [WT32-SC01 Plus](#wireless-tag-wt32-sc01-plus) | | | | | | |
| [LCD 4B](#waveshare-lcd-4b) | ✓ | ✓ | | | | |
| [GUITION 4848S040](#guition-esp32-4848s040) | | | | | | |
| [P4 LCD 7B](#waveshare-p4-lcd-7b) | | ✓ | | | | ✓ |

A tick means that PopkaStudio uses it on that board. All of them have Wi-Fi, except the RP2350 one. Video plays on the 7″ board only.

**Community boards** were added by people who own them. They tested them, I haven't: often I don't have that board. To add yours, see [CONTRIBUTING.md](../CONTRIBUTING.md).

**Board makers:** if you want your board in PopkaStudio, write to **lastmail.sk@gmail.com**.

## Waveshare AMOLED 1.75C

A round 1.75″ AMOLED, 466 × 466, with a speaker and microphones. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm)

- Load and Live also work over Wi-Fi, while the board gets power from any USB charger. The first Load goes by cable.
- Not tried on this board yet: PopkaMaps and the iPhone app. Both run on its twin, the 1.75-G.

## Waveshare AMOLED 1.75, 1.75-B and 1.75-G

The same round screen, plus a clock chip, a microSD slot and, on the -G, GPS. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm)

- Everything the 1.75C has, except Load over Wi-Fi.
- Music also plays MP3 and WAV files from the card's `/music` folder ([YKatrechko](https://github.com/YKatrechko) added it). The card must be FAT32. Most cards over 32 GB come as exFAT: format them to FAT32 first.
- Not used yet: GPS.
- Not tried yet: a real battery, waking up by motion, keeping the time while the board is off.

## Waveshare AMOLED 2.06

A rectangular 2.06″ AMOLED watch with a strap, 410 × 502, with a speaker, microphones, a clock chip, a microSD slot and a vibration motor. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm)

- The board of PopkaWatch from the video. It has the most features: the timer, the charging dock, the one-color theme and more are [only here for now](features.md).
- Works upright and on its side, turned left or right. Every screen has its own layout for each way.
- Load and Live also work over Wi-Fi. PopkaWatch keeps Wi-Fi off to save the battery and updates from **Settings → Update** on the watch.
- Not finished: Steps can stay at 0 ([#28](https://github.com/PopaSpinka/PopkaStudio/issues/28)).

## Waveshare AMOLED 1.8 V2

Community board by [khromov](https://github.com/khromov). A rectangular 1.8″ AMOLED, 368 × 448, with a speaker, one microphone, a clock chip and a microSD slot. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-amoled-1.8.htm)

- Only the V2 works: a CO5300 panel and a CST820 touch. The first version (SH8601, FT3168) isn't supported.
- Shows the 2.06's screens at its own size.
- Music also plays MP3 and WAV files from the card's `/music` folder (FAT32).
- Not tried yet: a real battery, charging, sleep, Wi-Fi, Bluetooth and Live.

## Waveshare RP2350 AMOLED 1.8 V2

Community board by [khromov](https://github.com/khromov), the first one here that is not an ESP32: a Raspberry Pi RP2350 with 520 KB of memory and 16 MB of flash. The glass is the AMOLED 1.8's, 368 × 448, with a speaker, a microphone, a motion sensor, a clock chip and a microSD slot. [Waveshare's page](https://www.waveshare.com/wiki/RP2350-Touch-AMOLED-1.8)

- Only the V2 works: a CO5300 panel and a CST820 touch. The first version (SH8601, FT3168) isn't supported.
- No Wi-Fi and no Bluetooth on the board, so there is no weather, no Radio and no Load over Wi-Fi. The time comes from the computer with a Load, and the clock chip keeps it.
- No extra memory (PSRAM) either: Recorder isn't offered, and a project has room for fewer screens at once than on the ESP32-S3. **Memory** in the board's menu shows how much is left.
- Its tools aren't part of the install. They download by themselves, once, with the first Load to this board or when you save its firmware: about 1.7 GB on the disk. Designing for it needs nothing extra.
- If Load can't reach the board, hold **BOOT**, plug the cable in and let go. The board shows up as a drive, and Load works as usual.
- In Always On and with the screen off the board really sleeps on the battery. A touch, picking it up, **PWR** or **BOOT** wakes it.
- Not used yet: the microSD slot.
- Not tried yet: a real battery and charging.

## Waveshare AMOLED 1.43C

Community board by [khromov](https://github.com/khromov). A small round 1.43″ AMOLED, 466 × 466, with a speaker, two microphones and a battery connector. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-amoled-1.43c.htm)

- Shows the round 1.75C's screens as they are.
- No motion sensor, clock chip or card slot, so there are no steps and no waking up when you raise your wrist.
- The battery percent is an estimate from its voltage. The board notices USB only while the battery is charging or a computer is connected. With a full battery, wake the watch first and then plug the cable in.
- **PWR** only turns the board on and off. If Load can't reach it, hold **BOOT** and press **PWR**.
- The iPhone app isn't offered: next to a full project there wasn't enough memory for Bluetooth.
- The panel runs at 80 MHz, above the 50 MHz in its datasheet. It was clean on the one board tried.
- Not tried yet: Wi-Fi, Bluetooth and a long run on the battery.

## Waveshare LCD 1.83

Community board by [khromov](https://github.com/khromov). A rectangular 1.83″ IPS LCD, 240 × 284, with a speaker, two microphones, a clock chip and a microSD slot. [Waveshare's page](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.83)

- Shows the 2.06's screens at its own, smaller size.
- No quick settings yet. Six of the weather widgets and the week arc don't fit this screen.
- A fast-moving edge can tear: the panel has no frame-sync line.
- In Always On the board stays awake to keep the backlight on, so on the battery it costs about as much as a dim screen.
- The panel runs at 80 MHz, Waveshare's examples use 24. It was clean on the one board tried.
- Not tried yet: a microSD card.

## Waveshare LCD 1.85B

Community board by [zimixin](https://github.com/zimixin). A round 1.85″ IPS LCD badge board, 360 × 360, on an ESP32-S3R8 with 8 MB PSRAM and 16 MB flash: a ST77916 panel on QSPI, CST816S touch, speaker and two microphones (ES8311 + ES7210), QMI8658 motion sensor, PCF85063A clock chip, BQ27220 battery gauge and a microSD slot. [Waveshare's page](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B)

- The round 466 px screens are laid out in proportion for its 360 px screen. The seven weather widgets don't fit it yet, so they aren't offered.
- Load also works over Wi-Fi: on USB power, or on the battery for 15 minutes after you tap **Studio** in quick settings (give one of its buttons the Studio action in the editor). The first Load goes by cable. A project has 3 MB of room: every screen fits at once, but not together with many clock styles.
- Music also plays MP3 and WAV files from the card's `/music` folder. A 2 GB card formatted on a computer (FAT32) wasn't seen by the board; once it was formatted on the board itself, everything worked, and the computer reads it too. PopkaStudio doesn't format cards: the author did it with ESP-IDF.
- The panel runs on QSPI at 80 MHz with no TE line; frames step on a 60 Hz timer.
- Only the BOOT button is readable; PWR only switches the board's power.
- The author checked it on a real board: the screens, touch, sound, Wi-Fi, weather, Radio, Pomodoro, music from the card and Load over Wi-Fi. Not tried yet: Bluetooth, the iPhone app, Live over Wi-Fi and a long run on the battery.

## Waveshare LCD 1.47

A tiny 1.47″ screen, 172 × 320, without touch. The first board here on the ESP32-C6: its Wi-Fi 6 and Bluetooth 5 work at the same time. [Waveshare's page](https://www.waveshare.com/esp32-c6-lcd-1.47.htm)

- Shows the big clock, tall or wide.
- With Wi-Fi and Bluetooth both on it is a bridge: what comes over Wi-Fi goes on over Bluetooth to another board.
- Not tried yet: the Bluetooth half of the bridge.

## Waveshare ESP32-S3-GEEK

Community board by [xandlom](https://github.com/xandlom). A USB-dongle ESP32-S3 board with a 1.14″ IPS LCD (ST7789, 240 × 135), 16 MB Flash, 2 MB PSRAM and a microSD slot, without touch, speaker, battery or motion sensor. [Waveshare's page](https://www.waveshare.com/esp32-s3-geek.htm)

- Shows watch-face layers, Wide (240 × 135) or Tall (135 × 240): you choose when you create a project.
- Wi-Fi and Bluetooth 5 (one at a time, as on other ESP32-S3 boards).
- Single-button navigation on **BOOT** (GPIO 0): single click switches to the next screen, double click runs the screen's action (e.g., next Agent mood, next page) or returns to Home, long press (~700 ms) turns the screen off; in the studio, System → Buttons → BOOT changes only this long press (Screen off, Always On or Lock). Serial commands: `screen N`, `next`, `action`, `boot [double|long]`.
- Not used yet: the microSD card slot (SD_MMC pins 33–38).
- The author ran it on a real board. Not tried yet: the microSD slot and long runs of Wi-Fi and Bluetooth.

## Wireless-Tag WT32-SC01 Plus

Community board by [dimonmontana](https://github.com/dimonmontana), the first one here. A 3.5″ screen, 320 × 480. [Shop page](https://www.seeedstudio.com/ESP32-Development-board-WT32-SC01-p-4735.html)

- Tall or wide: you choose when you create a project.
- Watch faces, the gallery, Weather, Settings, About, quick settings, Pomodoro and the games. Weather widgets when it's wide.
- No sound, radio or video.

## Waveshare LCD 4B

A square 4″ panel, 480 × 480, that fits a wall box, with a speaker, microphones and a battery connector. [Waveshare's page](https://www.waveshare.com/esp32-s3-touch-lcd-4b.htm)

- Every screen has a layout for the square. Screens drop frames while the radio plays.
- It can listen for your PopkaWatch and show who is home: **System → Receiver**.
- Not used yet: the motion sensor.
- Not tried yet: a real battery and Bluetooth from a phone.

## GUITION ESP32-4848S040

Community board by [megane999](https://github.com/megane999). A square 4″ wall panel, 480 × 480. [GUITION's page](https://www.guition.com/esp32-display-module/4-inch-esp32s3-display-module)

- The same layouts as on the LCD 4B, at about 56 frames per second, as fast as this panel goes.
- No battery, speaker, microphones or motion sensor, so there is no Music, Recorder or Radio.
- USB goes through a CH340 chip. The board appears as `/dev/cu.usbserial-…` on a Mac (`/dev/cu.wchusbserial…` with WCH's own driver) and as a COM port on Windows.
- Not tried yet: Bluetooth, Live and Always On over a long time.

## Waveshare P4 LCD 7B

A 7″ screen, 1024 × 600, on the ESP32-P4, with a speaker, microphones and a microSD slot. [Waveshare's page](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-7b.htm)

- Wide or tall (600 × 1024, USB at the bottom): you choose when you create a project. Every screen has a layout for both.
- The only board with Video: clips from a microSD card or from your computer over Wi-Fi. Wide only for now.
- PopkaMaps, wide only, at about 30 frames per second: **Layers → Maps**.
- Both versions of the chip, v1.x and v3, are recognized automatically.
