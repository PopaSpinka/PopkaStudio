# Credits, license and privacy

[Main page](../README.md) · [Русский](credits.ru.md)

[Thank you](#thank-you) · [License](#license) · [What the license doesn't cover](#what-the-license-doesnt-cover) · [Privacy](#privacy) · [Radio stations](#radio-stations) · [Ideas and numbers](#ideas-and-numbers) · [Third-party parts](#third-party-parts) · [Trademarks](#trademarks)

Made by **[PopaSpinka](https://github.com/PopaSpinka)** together with **Claude** (Anthropic): every screen, every spring, every pixel. Thank you, Claude.

## Thank you

- **[khromov](https://github.com/khromov)** — the AMOLED 1.8 V2, AMOLED 1.43C and LCD 1.83 boards.
- **[dimonmontana](https://github.com/dimonmontana)** — the WT32-SC01 Plus, the first community board, and the start of the gallery that opens from the side.
- **[megane999](https://github.com/megane999)** — the GUITION ESP32-4848S040 board.
- **[xandlom](https://github.com/xandlom)** — the ESP32-S3-GEEK board and its one-button navigation.
- **[zimixin](https://github.com/zimixin)** — the LCD 1.85B board, with music from its microSD card and Load over Wi-Fi; the studio's **Memory** window.
- **[YKatrechko](https://github.com/YKatrechko)** — the Pomodoro app, Music from a microSD card on the AMOLED 1.75, and tests of the 1.75 without the “C”.
- **[wufwufmakc](https://github.com/wufwufmakc)** — PopkaStudio on Windows.
- **[caseyjkey](https://github.com/caseyjkey)** — Load over Wi-Fi on the round 1.75C.
- **[presetslrdev](https://github.com/presetslrdev)** — an editor that stays quick over a long session, previews built on Windows, a project that remembers its board, and the time zone taken from your computer.

## License

[MIT](../LICENSE): free for everyone and for anything, for yourself, for learning, for work, for devices you sell with firmware made in PopkaStudio. Keep the copyright notice and the license text with the code. It comes as is, with no warranty. The watches you design are yours.

Versions up to 2.1 were published under PolyForm Noncommercial 1.0.0. They are under MIT now too.

## What the license doesn't cover

- **Weather.** [Open-Meteo](https://open-meteo.com)'s free API is for noncommercial use only. A product you sell needs its own Open-Meteo plan or another weather source.
- **Radio.** You get no rights to the stations' streams, names or logos, or to the data of the [Radio Browser](https://www.radio-browser.info) catalog, and no promise that a station may be played on a product you sell. A company that ships the radio chooses its own default stations, gets the permissions that the broadcasters and the collecting societies of its markets require, and names its own product in the radio's User-Agent (`firmware/PopkaWatch/radio_net.h`).
- **The map.** The streets, buildings and parks of central Manhattan (`firmware/PopkaWatch/gpsmap_data.h`) are map data © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, under the Open Database License (ODbL).

Third-party parts keep [their own licenses](#third-party-parts).

## Privacy

No accounts, no telemetry.

- **The studio** talks to [Open-Meteo](https://open-meteo.com) for the weather and the search of cities, to [Zippopotam.us](https://zippopotam.us) when you look up a US ZIP code, and to GitHub, at most once an hour, for the list of PopkaStudio's releases. GitHub gets the same request any browser makes, nothing about you.
- **The board** connects to your Wi-Fi only if you turn Wi-Fi on: for the time (public NTP servers), the weather (Open-Meteo) and the radio.
- **Radio** asks the [Radio Browser](https://www.radio-browser.info) catalog for its lists and tells it when you start one of its stations: an anonymous count of listens, as the catalog asks its apps to do. The sound comes straight from the station's own server.
- **Stream** (Video on the 7″ board), while it is on, lets the board download the clips of one folder from your computer over your home network. Nothing else, and nothing is written.
- **The iPhone app** gets the weather from Open-Meteo. The sound of a voice question goes to Soniox, and only after you put your own Soniox key into the app.

## Radio stations

PopkaStudio doesn't store, record or rebroadcast any audio. **Radio** is a player: you pick stations from the [Radio Browser](https://www.radio-browser.info) community catalog or add your own, and the board plays the stream straight from the broadcaster's server, as any internet radio does.

A new project starts with stations whose broadcasters publish their links for other players: [Radio Paradise](https://radioparadise.com/listen/stream-links) (four mixes), Radio Swiss Classic and Radio Swiss Jazz.

Station names, programs and music belong to the stations and their rights holders. PopkaStudio is not affiliated with them and not endorsed by them. Each broadcaster's own terms apply to your listening, and some allow personal use only.

**Broadcasters:** to have your station taken out of the defaults or put in, open an [issue](https://github.com/PopaSpinka/PopkaStudio/issues) or write to **lastmail.sk@gmail.com**.

## Ideas and numbers

The code is written from scratch. The motion follows published open-source numbers. No firmware or app was decompiled, and no code was taken from GPL projects.

| Source | License | What was used |
| --- | --- | --- |
| [androidx](https://github.com/androidx/androidx), Compose for Wear OS | Apache 2.0 | spring stiffness and damping, durations and easing curves, how cards shrink at the edge, swipe back |
| [Horologist](https://github.com/google/horologist) | Apache 2.0 | the player: sizes, the progress ring, icon timing |
| [wear-os-samples](https://github.com/android/wear-os-samples) | Apache 2.0 | how a screen is put together from components |
| [PebbleOS](https://github.com/coredevices/PebbleOS) | Apache 2.0 | screen transitions on a microcontroller |
| [Material Components for Android](https://github.com/material-components/material-components-android) | Apache 2.0 | the 7″ board's transitions: the shared axis, its time, distance and easing |
| [Thinking Orbs](https://github.com/yogesharc/thinking-orbs) by [Yogesh](https://github.com/yogesharc) | MIT | the idea and look of the Agent's ball of dots: the 20° tilt, dimmer and smaller far dots, a blink and a lighthouse beam among its moods (the code is our own) |

## Third-party parts

| What | Author | License |
| --- | --- | --- |
| Google Sans Flex font (downloaded by the installer; glyphs rendered into the firmware) | Google | [SIL OFL 1.1](https://openfontlicense.org) |
| Nunito font (Russian letters on the board's screen; glyphs rendered into the firmware) | Vernon Adams, Jacques Le Bailly | [SIL OFL 1.1](https://openfontlicense.org) |
| Instrument Serif and JetBrains Mono fonts (the Serif and Terminal clocks; downloaded when first used, glyphs rendered into the firmware) | Instrument; JetBrains | [SIL OFL 1.1](https://openfontlicense.org) |
| Press Start 2P, DotGothic16 and Handjet fonts (letters made of dots, `firmware/PopkaWatch/pixelfonts.h`) | CodeMan38; Fontworks Inc.; Rosetta Type (David Březina, Tereza Rubášová) | [SIL OFL 1.1](https://openfontlicense.org) |
| X11 misc-fixed fonts 5×8, 6×13 and 7×13 Bold (letters made of dots, `firmware/PopkaWatch/pixelfonts.h`) | the authors of the X11 fonts | public domain |
| Font Awesome Free icons (downloaded by the installer; rendered into the firmware) | Fonticons, Inc. | [CC BY 4.0](https://fontawesome.com/license/free) |
| Material Symbols Rounded icons (the Dot watch face; rendered into the firmware) | Google | Apache 2.0 |
| Map of central Manhattan | [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors | ODbL |
| Weather data | [Open-Meteo.com](https://open-meteo.com) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| US ZIP code lookup | [Zippopotam.us](https://zippopotam.us) | free API |
| Radio station catalog | [Radio Browser](https://www.radio-browser.info) community | free API, for free and non-free software |
| Helix MP3 decoder (Radio, and Music from a microSD card; part of the ESP32 Arduino core, not in this repository) | RealNetworks; [esp-libhelix-mp3](https://github.com/chmorgan/esp-libhelix-mp3) | RPSL 1.0 / RCSL |
| Music: 20-second excerpts of [Musopen](https://musopen.org) recordings | see [firmware/music](../firmware/music/README.md) | public domain, CC0 |
| ES8311 codec register sequence (`lib/Halo/src/halo_audio.cpp`) | based on Espressif's es8311 driver | Apache 2.0 |
| Board pins and display start-up sequence | based on Waveshare's examples ([AMOLED-1.75C](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C), [AMOLED-1.75](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75), [AMOLED-1.43C](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.43C), [LCD-1.83](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.83), [LCD-1.85B](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B), [LCD-4B](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4B) and its [board support package](https://github.com/waveshareteam/Waveshare-ESP32-components)) | Apache 2.0 |
| GUITION ESP32-4848S040 pins and display start-up table (`lib/Halo/src/ports/s3_guition4848`) | based on [Arduino_GFX](https://github.com/moononournation/Arduino_GFX)'s ST7701 type-9 table and its ESP32-4848S040 example | BSD |
| [ArduinoJson](https://arduinojson.org) (`lib/ArduinoJson`) | Benoît Blanchon | MIT |
| [Emscripten](https://emscripten.org) runtime (`studio/web/build`) | Emscripten authors | MIT |
| [Electron](https://www.electronjs.org) (the optional Mac app) | OpenJS Foundation | MIT |
| The board photo | PopaSpinka | part of this repository |

## Trademarks

PopkaStudio is an independent project. It is not affiliated with or endorsed by any company named here.

Wear OS and Android are trademarks of Google LLC; iPhone, Xcode and App Store of Apple Inc.; ESP32 of Espressif Systems; Waveshare of Waveshare Electronics; Wireless-Tag and GUITION of their owners. GTA, Need for Speed, Cyberpunk and Fallout belong to their owners: the map themes with these names are sets of colors, no files from the games are used.
