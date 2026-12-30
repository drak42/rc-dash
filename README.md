# RC dash display

© 2026 Christopher Eslick. Free software under the [GPL-3.0-or-later](LICENSE).

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/drak42)

> **Work in progress. All contributions are welcome:** ideas, test results, fixes, and new boards or screens. See [CONTRIBUTING.md](CONTRIBUTING.md).

A tiny working car screen for an RC dashboard. It has a map with turn directions, music, gauges, a trail page with roll, pitch and g-force, a run recorder, and a home page, in its own trail-truck style.
One program runs on several ESP32 boards and common small screens, and the layout fits itself to the screen.
The driver's phone can supply the real time, music, notifications, directions (Android), speed, position and streets. With no phone it drives a made-up city by itself.

![The printed pod](docs/renders/pod_front.png)

![Every page on the 1.14" screen, 240x135](docs/screens_240x135.png)

| Square screen, 240x240 | Smallest screen, 160x80 |
|---|---|
| ![Every page at 240x240](docs/screens_240x240.png) | ![Every page at 160x80](docs/screens_160x80.png) |

These pictures come from the PC simulator, not from a real screen.

**Building one?** The [build guide](docs/BUILD.md) lists everything you need and how to wire it. The [loading guide](docs/LOAD.md) shows how to get the software onto the ESP32, step by step.

Try it now: open `web/index.html` in a browser. It runs the same code as the car, engine sound included.

Versions and changes: [CHANGELOG.md](CHANGELOG.md). The start screen shows which version is loaded.

## Pick a board and a screen
Any board works with any screen. The ready-made setups cover every screen; for another mix, set one board and one screen in `platformio.ini`. What each setup name means is in the [loading guide](docs/LOAD.md).

| Board | Name | Notes |
|---|---|---|
| Seeed XIAO ESP32S3 | `BOARD_XIAO_S3` | Recommended: tiny and fast |
| Seeed XIAO ESP32C3 | `BOARD_XIAO_C3` | Cheaper, slower drawing |
| ESP32 dev board (WROOM-32) | `BOARD_ESP32_DEV` | The common 30 or 38 pin board |
| ESP32-S3 dev board | `BOARD_S3_DEV` | DevKitC-1 and copies with 8 MB flash or more |
| LILYGO T-Display | `BOARD_T_DISPLAY` | 1.14" screen built in, use `SCREEN_114` |
| Waveshare ESP32-S3-LCD-1.47 | `BOARD_WS_147` | 1.47" screen built in, use `SCREEN_147` |

| Screen | Name | Pixels | Chip | Ready-made setups |
|---|---|---|---|---|
| 0.96" | `SCREEN_096` | 160x80 | ST7735S | `xiao_s3_096` |
| 1.14", Adafruit Newxie (recommended) | `SCREEN_114` | 240x135 | ST7789 | `pod`, `pod_full` |
| 1.14", other makes | `SCREEN_114` | 240x135 | ST7789 | `xiao_s3_114`, `xiao_c3_114`, `esp32_full`, `t_display` |
| 1.3" or 1.54" square | `SCREEN_13` | 240x240 | ST7789 | `xiao_s3_13` |
| 1.3" square, 7 pins, no CS | `SCREEN_13_NOCS` | 240x240 | ST7789 | `esp32_13` |
| 1.47" | `SCREEN_147` | 320x172 | ST7789 | `xiao_s3_147`, `ws_147` |
| 1.8" | `SCREEN_18` | 160x128 | ST7735S | `esp32_18` |
| 1.9" | `SCREEN_19` | 320x170 | ST7789 | `s3_dev_19` |
| 2.0" | `SCREEN_20` | 320x240 | ST7789 | `xiao_s3_20` |
| 2.2", 2.4" or 2.8" | `SCREEN_28` | 320x240 | ILI9341 | `esp32_28` |

Not supported: ESP32-S2 (no Bluetooth), ESP32-C6 (needs a newer toolkit), round, e-paper and parallel screens.

Your own mix goes in `platformio.ini`:
```
[env:mine]
board = esp32dev
build_src_flags = -DBOARD_ESP32_DEV -DSCREEN_114
```
Different wiring: add for example `-DPIN_CS=15`. Cheap screens vary: if the colours look negative add `-DSCREEN_INVERT=0` (or 1); if red and blue are swapped add `-DSCREEN_SWAP=1` (or 0); if the picture is shifted, change the offsets in `src/board.h`.

## Wiring
| Screen pin | XIAO S3 or C3 | ESP32 dev | ESP32-S3 dev |
|---|---|---|---|
| SCL / CL / SCK | D8 | 18 | 12 |
| SDA / DA / MOSI | D10 | 23 | 11 |
| CS | D1 | 5 | 10 |
| DC | D2 | 21 | 9 |
| RES / RST | D3 | 22 | 8 |
| BLK / BL | D4 | 4 | 7 |
| VCC, GND | 3V3, GND | 3V3, GND | 3V3, GND |
| Extra button to GND (optional) | D5 | 27 | 6 |
| Throttle signal (optional) | D7 | 26 | 5 |

- **The 5V pin takes 5 V only.** Many RC BECs give 6 to 8.4 V, which would destroy the board. Use a 5 V regulator, and don't feed 5V while USB is plugged in.
- Throttle: a Y-lead from the receiver. Above 3.3 V it needs a divider (10k in series, 20k to ground). Share the ground.
- BL goes straight to a pin only on modules with their own backlight transistor (most have one, the Newxie does).

## Extras
All optional, and all off until you give them a pin. Pick what you want and which pins it uses in `platformio.ini`:

| Extra | Pins | What it adds |
|---|---|---|
| Motion sensor | `PIN_IMU_SDA`, `PIN_IMU_SCL` | Roll, pitch, g-force, jumps, rollover warning |
| GPS module | `PIN_GPS` | Speed, direction, position, and recorded runs as GPX files |
| Drive battery | `PIN_BAT` | Real voltage, low warning. **Only through two resistors** |
| Speaker with amplifier | `PIN_SPK` | Engine sound, horn, tones |
| Wheel sensor | `PIN_WHEEL` | True speed at crawling pace, also indoors |

Example: `build_src_flags = -DBOARD_XIAO_S3 -DSCREEN_114 -DPIN_RST=-1 -DPIN_IMU_SDA=8 -DPIN_IMU_SCL=43 -DPIN_BAT=1`. Every other pin can be changed the same way (`PIN_THR`, `PIN_BTN`, `PIN_BTN2` and the screen pins), and `-1` switches it off. The build stops with a message if two parts share a pin. Good pins for each board and the wiring are in the [build guide](docs/BUILD.md).

![Wiring with every extra except the wheel sensor](docs/wiring.svg)

## Load it
You need Python 3. Set it up once:
```
python -m venv .venv
.venv\Scripts\pip install platformio ziglang pillow
```
Then connect the board and run:
```
.venv\Scripts\pio run -e pod -t upload
.venv\Scripts\pio device monitor
```
**New to this, or on macOS or Linux?** Follow the [loading guide](docs/LOAD.md). It has the setup name for each board and help for when loading fails.

`pod` is the XIAO ESP32S3 with the Adafruit Newxie 1.14" screen. A printed case for that pair is a separate design, shown below.

## Printed case and boxes
The printed parts for the dash, shown as computer renders. Nothing has been printed yet. The printable files are not in this repository, and the pictures and designs are not covered by the software licence (see Licences).

![Pod, sensor box and sound box](docs/renders/full_set.png)

| Trail page | Music page |
|---|---|
| ![Pod with the trail page](docs/renders/pod_trail.png) | ![Pod with the music page](docs/renders/pod_music.png) |

| Pod from behind | Pod, back of the lid |
|---|---|
| ![Pod on its stand from behind](docs/renders/pod_back.png) | ![Engraved lid](docs/renders/pod_copyright.png) |
| **Pod taken apart** | **Pod open** |
| ![Pod taken apart](docs/renders/pod_exploded.png) | ![Inside the pod](docs/renders/pod_inside.png) |
| **Sensor box: GPS and motion sensor** | **Sound box: speaker and amplifier** |
| ![Sensor box taken apart](docs/renders/sensor_box_exploded.png) | ![Sound box taken apart](docs/renders/sound_box_exploded.png) |
| **Both boxes** | **Both boxes open** |
| ![Both boxes closed](docs/renders/extras_front.png) | ![Both boxes open](docs/renders/extras_inside.png) |
| **Pod parts** | **Box parts** |
| ![Printed parts of the pod](docs/renders/pod_print_layout.png) | ![Printed parts of the boxes](docs/renders/boxes_print_layout.png) |

## Controls
Short press: next screen. Hold: home. Hold 4 seconds: turn the picture upside down (remembered).
On the trail page with a motion sensor, hold does something else: it saves the way the car stands now as level and clears the highest values.

On the Run page, hold gets your recorded runs, see below.

On the home page, hold and let go: next colour theme.

## Colours
![Every theme, one row each](docs/themes.png)

There are six ready-made themes: Trail (the original), Daylight, Midnight, Neon, Racing green and High contrast. Change them with the button as above, or under **Colours** on the phone page. The dash remembers the last one.

**Make your own:** pick "Your own" on the phone page. It starts as a copy of the theme you had, and you choose ten colours: background, boxes, top bar, text, soft text, three accent colours, map land and map roads. The preview changes as you pick, and the page warns you when something would be hard to read. Your colours also travel as one line of text, so you can share them or paste someone else's.

Red and amber warnings look the same in every theme. The dash works out the night map, parks and water from your land and road colours.

**No phone page?** Change the colours of a ready-made theme in `src/theme.h` and load the software again.

## Recorded runs
With a GPS module fitted, the dash records each run by itself. Recording starts once the car has driven a few metres, and a red dot shows next to the clock. Each time you switch on, a new run begins.

To get the files, on an iPhone or any other phone or computer:
1. Press until the Run page shows, then hold the button and let go. The dash restarts as a small Wi-Fi network. Bluetooth is off for as long as this lasts.
2. Scan the code on the dash with the phone's camera, or join the network with the password shown.
3. The dash now shows a second code. Scan it, or open `http://192.168.4.1` in Safari or Chrome. If the phone says the network has no internet, stay connected.
4. Tap **Save GPX**. On an iPhone the file goes to Files, Downloads, and from there to any app that opens GPX files.
5. Press the dash's button. It goes back to normal, and does so by itself after ten minutes without use.

There is room for about 15 hours of driving. When the space is full, recording stops with a message; the dash never deletes a run by itself. Pulling the battery costs at most the last 10 seconds or so. A run holds position, height, time and speed, plus tilt and battery voltage if you fitted those parts. Times in the file are UTC, as GPX requires.

**Privacy:** the runs show where you drove. They stay on the dash until you delete them, and whoever holds the dash can read them. Turn recording off on the phone page, or leave it out with `-DRUN_LOG=0`.

## Phone
**iPhone, no app:** Settings > Bluetooth > RC Dash, then allow notifications. The dash then shows the iPhone's time, the song playing, and new messages and calls.

**Android, with the free app Gadgetbridge:** the dash shows the time, the song playing, messages and calls, and real turn-by-turn directions from Google Maps, OsmAnd or CoMaps.
1. Install [Gadgetbridge](https://gadgetbridge.org) from F-Droid and give it the permissions it asks for, notification access included.
2. In its settings, under Discovery and Pairing options, turn on "Discover unsupported devices".
3. Add a device, long-press **RC Dash** in the list, pick "Add test device" and choose **Bangle.js** as the type. The dash uses the same message format.
4. For directions, turn on your navigation app in Gadgetbridge's settings. For Google Maps, also allow Maps notifications in Gadgetbridge, and switch off "Live Updates" for Maps in the Android settings if the turns don't arrive.
5. For real speed, turn on "Use phone GPS data" in the device's settings and "Keep location updated" in Gadgetbridge's own settings. The dash asks for positions when it connects.

Without street data the map page becomes one large turn sign. To avoid step 3's long press, build with `'-DBT_NAME="Espruino RC Dash"'`: Gadgetbridge then recognises the name.

**GPS and real streets, iPhone or Android:** these need the phone page, `web/index.html`, on an https address. Android: Chrome. iPhone: a Web Bluetooth browser such as Bluefy, not Safari. The page also sends typed songs and messages.

The phone page's GPS follows the phone, not the car, unless the car has its own GPS module. "Show the real streets" sends the phone's location to the OpenStreetMap Overpass service. Anyone nearby can connect to the dash; it can only change what the screen shows and its colours, play or mute sounds, and turn recording on or off. It can't read your recorded runs.

## Simulated, not measured
Checkpoint and hazard reports, traffic, and the route when no phone is sending directions. With no sensor or throttle signal at all, the battery, motor and trail readings are made up too and marked DEMO. Once one is fitted, whatever has no sensor shows `--`; motor temperature always does.

## Tested so far
Every screen shape, the sound, and the handling of phone messages, motion and GPS readings, and recording and downloading runs are tested on a PC with made-up data. The GPX file passes the official GPX 1.1 check, and all fifteen setups in `platformio.ini` compile. **Nothing has run on real hardware yet**: screen offsets and colours, frame rate, the Bluetooth link, the sensors, the speaker, saving runs and the Wi-Fi download still need a real board.

## For developers
`src/dash.cpp` screens, `src/theme.h` colour themes, `src/gfx.h` drawing, `src/ios.h` iPhone messages, `src/android.h` Gadgetbridge messages, `src/board.h` boards, screens and pins, `src/extras.h` sensors and speaker, `src/motion.h` tilt and g-force, `src/gps.h` GPS text, `src/track.h` recording and GPX, `src/share.h` storage and Wi-Fi download, `src/sound.h` engine and tones, `docs/PROTOCOL.md` phone messages.
`sh tools/test.sh` tests on the PC (once first: `pio pkg install -e pod`), `sh tools/build_web.sh` rebuilds the page, `node sim/web_test.mjs` tests it.

## Support
If you like the project, you can [buy me a coffee](https://buymeacoffee.com/drak42) ☕. Test results, ideas and fixes are just as welcome: see [CONTRIBUTING.md](CONTRIBUTING.md).

## Licences
This software: GPL-3.0-or-later. Anyone may use, change and share it, also commercially, as long as versions they pass on keep the same licence and come with their source code.

The pictures in `docs/renders/` and the printed designs they show: © 2026 Christopher Eslick. All rights reserved. They are not covered by the GPL.

Also not covered: the Inter font (SIL Open Font License, `tools/fonts/Inter-OFL.txt`, also baked into `src/font_data.h`); LovyanGFX, NimBLE-Arduino and the ESP32 Arduino core, downloaded when you build; map data, © OpenStreetMap contributors (ODbL).

This project is not connected with or approved by Apple, Google, Gadgetbridge, Espruino, Adafruit, Seeed or any other company named here.
