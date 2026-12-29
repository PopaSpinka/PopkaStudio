# Installing PopkaStudio

[Main page](../README.md) · [Русский](install.ru.md)

[macOS and Linux](#macos-and-linux) · [Windows 10 and 11](#windows-10-and-11) · [First project](#first-project) · [Updates](#updates) · [Your files](#your-files) · [If something goes wrong](#if-something-goes-wrong)

## macOS and Linux

```bash
curl -fsSL https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.sh | bash
```

When it finishes, start PopkaStudio:

```bash
popkastudio
```

It opens **http://localhost:8466** in your browser. If the terminal doesn't know this command, use the full path from the installer's last lines.

What it installs:

- `~/PopkaStudio`: the studio, its own Python with numpy, Pillow, pyserial and fontTools ([uv](https://docs.astral.sh/uv/)), [arduino-cli](https://arduino.github.io/arduino-cli/) and the fonts.
- `~/Library/Arduino15` on a Mac, `~/.arduino15` on Linux: the ESP32 core 3.3.11 and its tools. This is the big part, about 7 GB and 5–20 minutes. The RP2350 board's tools (the Arduino core `rp2040:rp2040`, 1.7 GB) come here too, but only if you use that board: with its first Load, or when you save its firmware.

On Linux it asks for your password once, so that you can use the USB port. Log out and back in after that.

To read the script before running it: `git clone https://github.com/PopaSpinka/PopkaStudio.git`, open `install.sh`, then run `./install.sh`.

## Windows 10 and 11

In PowerShell, no administrator rights needed:

```powershell
powershell -ExecutionPolicy Bypass -c "irm https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.ps1 | iex"
```

You need [git](https://git-scm.com/download/win). If you don't have it, run `winget install --id Git.Git -e` and open a new PowerShell window.

Then start **PopkaStudio** from the Start menu, or type `popkastudio` in a new terminal window. It opens **http://localhost:8466**. The small PopkaStudio window in the taskbar is its helper: close it, and PopkaStudio stops.

- The studio goes into `%USERPROFILE%\PopkaStudio`, the ESP32 core and its tools into `%LOCALAPPDATA%\Arduino15` (about 7 GB, 5–20 minutes).
- The board needs no driver: it shows up as a COM port.
- To add clips to Video on the 7″ board, install ffmpeg too: `winget install ffmpeg`.
- To read the script before running it: `git clone https://github.com/PopaSpinka/PopkaStudio.git`, open `install.ps1`, then run `powershell -ExecutionPolicy Bypass -File .\install.ps1`.

PopkaStudio came to Windows thanks to [wufwufmakc](https://github.com/wufwufmakc).

## First project

1. Pick your board on the left of the start window and press **New**. The project starts as an empty black screen.
2. At the top left, open **Home** (clocks, dates, weather and other parts of a watch face) or **App** (gallery, weather, music and other apps) and click what you need. A green frame marks what the project already has.
3. Plug the board in with a USB-C cable and press **Load** at the top right. The first Load takes a minute or two, the next ones are faster.

A new project has Wi-Fi off, and the clock takes the time from your computer at each Load. For the exact time and live weather, turn on **System → Wi-Fi** and pick your network: the list shows what the board sees.

To keep the firmware that is on the board now, click the board's name, then **Check the board** and **Save its firmware**. The copy goes to `studio/backups/`, with `restore.txt` that says how to put it back. The factory demo of the 1.75C is also in [Waveshare's examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C).

## Updates

A blue number on the heart at the top right means that new versions are out. Click the heart, see what's new and press **Update to …**: PopkaStudio updates itself and restarts. Then press **Load** to put the new firmware on the board.

Your projects and everything you made stay as they are. If you changed PopkaStudio's own files, your changes move to the new version.

To go back to the version before, press **Back to …** in the heart's window or run `popkastudio back` in the terminal. Running the installer again also updates PopkaStudio.

## Your files

Your projects are in `PopkaStudio-mine/projects/`, next to PopkaStudio's folder. Updating, deleting or reinstalling PopkaStudio doesn't touch them.

The Wi-Fi password stays on your computer, in `studio/secrets/`, and goes only into the firmware PopkaStudio builds.

## If something goes wrong

- **The board isn't in the list.** Try another cable, some only carry power. On Linux, log out and back in after installing. On Ubuntu, ModemManager can hold the port: `sudo systemctl stop ModemManager`. On Windows, close the Arduino IDE or a serial monitor: only one program at a time can use a COM port.
- **The RP2350 board: “picotool can't open the board”.** Only **Check the board** and **Save its firmware** on Linux need this, Load doesn't. Put Raspberry Pi's [60-picotool.rules](https://github.com/raspberrypi/picotool/blob/master/udev/60-picotool.rules) into `/etc/udev/rules.d/` and plug the board in again.
- **Load can't reach the board.** Hold **BOOT**, unplug the cable, plug it back in, let go of **BOOT** and press **Load again**. PopkaStudio shows these steps too.
- **Load failed.** The log is under the Load button. Open an [issue](https://github.com/PopaSpinka/PopkaStudio/issues) and attach it.
- **The board hangs.** Hold **PWR** for 8–10 seconds, then turn it on again.
- **Something doesn't work on Windows.** Open an [issue](https://github.com/PopaSpinka/PopkaStudio/issues) with the log from the PopkaStudio window.
