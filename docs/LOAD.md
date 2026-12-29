# Load the software onto the ESP32
© 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later

> **Work in progress, contributions welcome.** The software compiles for every setup below, but nobody has loaded it onto a real board yet. Please report what you find.

You do this once at the start, and again when you want a newer version. The first time takes a while, mostly downloading. No programming needed.

## 1. What you need
- The ESP32 board. Loading works without the screen, so you can try this first.
- A computer with Windows, macOS or Linux, internet, and about 3 GB of free space.
- A USB **data** cable that fits the board. Many cables only charge, and those don't work.

**Never have the car's 5 V and USB connected at the same time.**

## 2. Install Python
You need Python 3.10 or newer. It is tested with 3.13.
- **Windows:** get it from [python.org](https://www.python.org/downloads/). Tick **Add python.exe to PATH** in the installer.
- **macOS:** get it from [python.org](https://www.python.org/downloads/).
- **Linux:** `sudo apt install python3 python3-venv` on Debian, Ubuntu or Raspberry Pi OS.

## 3. Download the project
1. On the [project page](https://github.com/drak42/rc-dash), click **Code**, then **Download ZIP**.
2. Unpack it to a short folder outside OneDrive or iCloud, such as `C:\rc-dash`. You are in the right folder when you see `platformio.ini`.
3. Open a command window in that folder. Windows 11: right-click an empty spot in the folder and choose **Open in Terminal**. macOS and Linux: open Terminal, type `cd `, drag the folder in and press Enter.

## 4. Install the loading tool
This puts [PlatformIO](https://platformio.org) inside the project folder. You do it once per folder.

**Windows**
```
python -m venv .venv
.venv\Scripts\pip install platformio
```
**macOS and Linux**
```
python3 -m venv .venv
.venv/bin/pip install platformio
```
From here on the commands are written for Windows. On macOS and Linux, type `.venv/bin/pio` instead of `.venv\Scripts\pio`.

## 5. Pick your setup
| Your board and screen | Setup name |
|---|---|
| XIAO ESP32S3 + Adafruit Newxie 1.14" | `pod` |
| The same, with motion sensor, GPS, battery and speaker | `pod_full` |
| XIAO ESP32S3 + another 1.14" ST7789 | `xiao_s3_114` |
| XIAO ESP32S3 + 0.96" | `xiao_s3_096` |
| XIAO ESP32C3 + 1.14" | `xiao_c3_114` |
| ESP32 dev board + 1.14", with every extra | `esp32_full` |
| ESP32 dev board + 1.3" square, 7 pins | `esp32_13` |
| ESP32 dev board + 1.8" | `esp32_18` |
| ESP32 dev board + 2.2", 2.4" or 2.8" ILI9341 | `esp32_28` |
| ESP32-S3 dev board + 1.9" | `s3_dev_19` |
| LILYGO T-Display | `t_display` |
| Waveshare ESP32-S3-LCD-1.47 | `ws_147` |

**Something else, or only some of the extras?** Open `platformio.ini` in a text editor, copy the block closest to yours to the end of the file, and give it a new name, such as `[env:mine]`. Then change the board, screen and pins. For example, a Newxie pod with only a GPS:
```
[env:mine]
board = seeed_xiao_esp32s3
build_src_flags = -DBOARD_XIAO_S3 -DSCREEN_114 -DPIN_RST=-1 -DPIN_GPS=4
```
If the block you copy has a `board_build.partitions` line, keep it. The names are in the [README](../README.md), and good pins are in the [build guide](BUILD.md).

## 6. Load it
1. Connect the board to the computer by USB. On an ESP32-S3 dev board with two sockets, use the one marked **UART** or **COM**.
2. Run this with your setup name in place of `pod`:
```
.venv\Scripts\pio run -e pod -t upload
```
3. Wait. The first time it downloads the ESP32 tools. The end must say **SUCCESS**.

## 7. Check that it works
With a screen connected, you see a gear, `RC DRIVE` and the version number, then the home page.

With or without a screen, you can read what the dash reports:
```
.venv\Scripts\pio device monitor
```
A line with the frame rate (`fps`) appears every five seconds. Press Ctrl+C to stop. Close this before you load again, because only one program can use the board at a time.

Next: wire the screen and extras with the [build guide](BUILD.md).

## Get a newer version
1. Save your recorded runs first. A normal update keeps your runs and settings, but some versions change how the storage is divided. The [changelog](../CHANGELOG.md) says so when that happens.
2. Download the new ZIP into a **new** folder and do step 4 there.
3. If you made your own `[env:mine]` block, copy it into the new `platformio.ini`.
4. Unplug the car's 5 V, connect USB and load as in step 6. The start screen shows the new version.

To wipe the board completely, **including settings and recorded runs**, run `.venv\Scripts\pio run -e pod -t erase`, then load again.

## If it doesn't work
| You see | Try |
|---|---|
| `python` is not found, or the Microsoft Store opens | Install Python from python.org with **Add python.exe to PATH** ticked, then open a new window. `py` may work in place of `python` |
| `Not a PlatformIO project` | You are in the wrong folder. Go to the one with `platformio.ini` |
| `Unknown environment names` | The setup name is misspelled. Type it as in the table |
| No board or port is found | Try another USB cable first, then another socket on the computer, without a hub. `.venv\Scripts\pio device list` shows what the computer sees |
| Still no port with an ESP32 dev board or T-Display | Install the driver for the board's USB chip: [CP210x](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers) or [CH340](https://www.wch-ic.com/downloads/CH341SER_EXE.html) or [CH9102](https://learn.adafruit.com/how-to-install-drivers-for-wch-usb-to-serial-chips-ch9102f-ch9102). The chip's name is printed on it or on the shop page. XIAO and Waveshare boards need no driver |
| It picks the wrong port | Name yours: add `--upload-port COM5`, with your own port, to the load command |
| It stops at `Connecting...` or `Failed to connect` | **XIAO:** unplug it, hold **B** (BOOT) while you plug it in, let go and load again. Press **R** (RESET) or replug afterwards. **Other boards:** hold **BOOT** while `Connecting...` shows |
| The port is busy or access is denied | Close the monitor and any other program that uses the board, such as Arduino IDE |
| Permission denied on Linux | Run `sudo usermod -a -G dialout $USER`, log out and in again. If that isn't enough, add [PlatformIO's USB rules](https://docs.platformio.org/en/latest/core/installation/udev-rules.html) |
| Loading breaks off halfway | Use a shorter cable, and disconnect the extras while you load |
| `Two things share one pin` | Two parts in your own block use the same pin. Move one, or switch it off with `-1` |
| It loads, but the picture is black, shifted or in odd colours | See the notes under "Pick a board and a screen" in the [README](../README.md) |

Still stuck? [Open an issue](https://github.com/drak42/rc-dash/issues) with your board, your setup name and the last lines from the window. If you had recorded runs open, leave out anything that shows where you drive.
