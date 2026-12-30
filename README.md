<h1 align="center">PopkaStudio</h1>

<p align="center">Make your own smartwatch on an ESP32 board.<br>Design it in the browser, press <b>Load</b>, and it runs on the real screen.</p>

<p align="center"><a href="#from-the-video-to-your-board">Install</a> · <a href="https://www.youtube.com/@PopaSpinka">YouTube</a> · <a href="#boards">Boards</a> · <a href="#support-the-project">Support</a> · <a href="README.ru.md">Русский</a></p>

![Street maps on a round ESP32 board: NFS mode, GTA style and Roadster](docs/screenshots/maps.webp)

<p align="center"><sub>PopkaMaps on a round 1.75″ board: the car drives around Manhattan by itself. Map data © <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors</sub></p>

PopkaStudio is a free, open-source editor for watches and small screens. The board's own code draws the preview, so the watch shows exactly what you see in the editor, at about 60 frames per second.

## From the video to your board

Both projects from [my videos](https://www.youtube.com/@PopaSpinka) are inside, ready to load. No coding needed.

**1. Install.** macOS and Linux:

```bash
curl -fsSL https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.sh | bash
```

Windows 10 and 11, in PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -c "irm https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.ps1 | iex"
```

The ESP32 tools take about 7 GB and 5–20 minutes. [What it installs, updates, what to do if it fails](docs/install.md)

**2. Open.** Run `popkastudio`, go to the **YouTube** tab and pick a project.

**3. Load.** Plug the board in with a USB-C cable and press **Load**.

![The YouTube tab with both projects](docs/screenshots/youtube.webp)

| ![PopkaMaps](docs/screenshots/popkamaps.webp) | ![PopkaWatch](docs/screenshots/popkawatch.webp) |
| --- | --- |
| **PopkaMaps** for the AMOLED 1.75<br>[Video](https://www.youtube.com/shorts/8k8irdwMmoA) · Board: [1.75](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?&aff_id=115935) or [1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm?&aff_id=115935) · [Bike mount](https://makerworld.com/en/models/3907343) | **PopkaWatch** for the AMOLED 2.06<br>[Video](https://www.youtube.com/watch?v=w9fAmMABi1w) · [Board](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm?&aff_id=115935) · [Case](https://makerworld.com/en/models/3784951-popkawatch#profileId-4360903) · [Wall stand](https://makerworld.com/en/models/3784904-popkawatch-ikea-scadis-stand) · [Charger](https://www.amazon.com/dp/B0FF1TRLVW?th=1) |

<sub>The board links in this table are affiliate links: part of the sale goes to PopkaStudio.</sub>

**PopkaWatch comes with 20 watch faces.** Swipe to look through them on the watch and tap the one you like:

![The 20 watch faces of PopkaWatch](docs/screenshots/faces.webp)

**And a 3D race.** Tilt your hand to steer, touch the screen to brake:

<img src="docs/screenshots/race.webp" width="420" alt="3D Race on the AMOLED 2.06">

## Make your own

![The editor: the speed on the map is selected, its place, size and color are on the right](docs/screenshots/editor.webp)

- Put clocks, weather, timers and maps on the screen. Move, resize and recolor every part.
- Link screens with taps and swipes, like frames in Figma.
- **Try** runs the watch in the browser. **Live** shows every change on the real board as you make it.
- Only what you add goes into the firmware.
- Write your own layer or a whole screen in C++: [DEVELOPMENT.md](DEVELOPMENT.md)
- English and Russian, in the studio and on the watch.

[Everything it can do](docs/features.md)

## Boards

![The start window: the boards on the left, your projects on the right](docs/screenshots/boards.webp)

| Board | Screen | Chip |
| --- | --- | --- |
| Waveshare [AMOLED 1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm) and [1.75](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) (-B, -G) | 1.75″ round, 466 × 466 | ESP32-S3 |
| Waveshare [AMOLED 2.06](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm) | 2.06″, 410 × 502 | ESP32-S3 |
| Waveshare [AMOLED 1.8 V2](https://www.waveshare.com/esp32-s3-touch-amoled-1.8.htm) | 1.8″, 368 × 448 | ESP32-S3 |
| Waveshare [RP2350 AMOLED 1.8 V2](https://www.waveshare.com/wiki/RP2350-Touch-AMOLED-1.8) | 1.8″, 368 × 448, no Wi-Fi or Bluetooth | RP2350 |
| Waveshare [AMOLED 1.43C](https://www.waveshare.com/esp32-s3-touch-amoled-1.43c.htm) | 1.43″ round, 466 × 466 | ESP32-S3 |
| Waveshare [LCD 1.83](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.83) | 1.83″, 240 × 284 | ESP32-S3 |
| Waveshare [LCD 1.85B](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B) | 1.85″, 360 × 360, round | ESP32-S3 |
| Waveshare [LCD 1.47](https://www.waveshare.com/esp32-c6-lcd-1.47.htm) | 1.47″, 172 × 320, big clock only | ESP32-C6 |
| Waveshare [ESP32-S3-GEEK](https://www.waveshare.com/esp32-s3-geek.htm) | 1.14″, 240 × 135, Wide or Tall | ESP32-S3 |
| Wireless-Tag [WT32-SC01 Plus](https://www.seeedstudio.com/ESP32-Development-board-WT32-SC01-p-4735.html) | 3.5″, 320 × 480 | ESP32-S3 |
| Waveshare [LCD 4B](https://www.waveshare.com/esp32-s3-touch-lcd-4b.htm) | 4″ square, 480 × 480 | ESP32-S3 |
| GUITION [ESP32-4848S040](https://www.guition.com/esp32-display-module/4-inch-esp32s3-display-module) | 4″ square, 480 × 480 | ESP32-S3 |
| Waveshare [P4 LCD 7B](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-7b.htm) | 7″, 1024 × 600 | ESP32-P4 |

The 1.8, 1.43C and 1.83 were added by [khromov](https://github.com/khromov), the WT32-SC01 Plus by [dimonmontana](https://github.com/dimonmontana), the GUITION by [megane999](https://github.com/megane999), the LCD 1.85B by [zimixin](https://github.com/zimixin). Thank you!

[What works on each board](docs/boards.md) · [Add your own board](CONTRIBUTING.md)

## The iPhone app

**PopkaWatch for iPhone** sends the weather and the exact time to the AMOLED 2.06 and 1.75 over Bluetooth. You build it in Xcode with your own Apple ID, free. [How to install it](docs/iphone-app.md)

## Support the project

PopkaStudio is free, but the boards I add to it aren't. You can help through [GitHub Sponsors](https://github.com/sponsors/PopaSpinka), [Buy Me a Coffee](https://buymeacoffee.com/popaspinka) or [Boosty](https://boosty.to/popaspinka). [Subscribing on YouTube](https://www.youtube.com/@PopaSpinka?sub_confirmation=1) is free and helps too.

## License

[MIT](LICENSE): use it for anything, including devices you sell. The weather comes from [Open-Meteo](https://open-meteo.com), whose free API is for noncommercial use only.

Made by [PopaSpinka](https://github.com/PopaSpinka) together with Claude (Anthropic). [Credits, privacy and legal notes](docs/credits.md)

<sub>PopkaStudio is an independent project. GTA, Need for Speed, Cyberpunk, Fallout, Waveshare, ESP32 and other names belong to their owners, who have nothing to do with it.</sub>
