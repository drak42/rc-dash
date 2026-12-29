# Build guide
© 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later

> **Work in progress, contributions welcome.** Nobody has built this on real hardware yet. It is tested on a PC only, so check each step as you go and please report what you find.

This guide builds the dash itself: board, screen, power and any extras you want. How you mount it is up to you.

## 1. Choose your parts
**You need**

| Part | Notes |
|---|---|
| ESP32 board | Seeed XIAO ESP32S3 is the smallest good choice. Others are in the [README](../README.md) |
| Screen | 1.14" 240x135 ST7789, for example the Adafruit Newxie (6113). Others are in the README |
| 5 V regulator (BEC) | At least 1 A, or 2 A with a speaker. Many car BECs give 6 to 8.4 V, which destroys the board |
| Thin silicone wire, 28 to 30 AWG, and a USB data cable | |

**Extras, take any you like**

| Extra | Part | Also needed |
|---|---|---|
| Motion | LSM6DSO, LSM6DSOX, LSM6DS3 or MPU6050 (GY-521) breakout, I2C | |
| GPS | TBS M10 (18 x 18 mm, 5 V) or a similar u-blox M10 module with built-in antenna and 3.3 V serial output | |
| Battery voltage | | 100k and 10k resistors, 100 nF capacitor |
| Sound | PAM8302 amplifier board and an 8 ohm speaker of 1 W or more | 1k resistor, 10 nF capacitor |
| Wheel speed | 3.3 V Hall switch with open-drain output, small magnet | |
| Throttle | Y-lead from the receiver | 10k and 20k resistors if the signal is above 3.3 V |

The BMI270 motion sensor is not supported yet.

## 2. Choose your pins
![Wiring of the pod_full setup](wiring.svg)

The picture shows `pod_full`: a XIAO ESP32S3 with the Newxie screen, motion, GPS, battery and speaker. The numbers in `platformio.ini` are **GPIO** numbers, and the XIAO prints **D** numbers.

| | XIAO ESP32S3 | ESP32 dev | ESP32-S3 dev | T-Display | Waveshare 1.47 |
|---|---|---|---|---|---|
| `PIN_IMU_SDA` | 8 (D9) | 32 | 17 | 21 | 5 |
| `PIN_IMU_SCL` | 43 (D6) | 33 | 18 | 22 | 6 |
| `PIN_GPS` | 4 (D3) * | 13 | 16 | 33 | 7 |
| `PIN_BAT` | 1 (D0) | 34 | 4 | 36 | 2 |
| `PIN_SPK` | 6 (D5) ** | 25 | 15 | 25 | 8 |
| `PIN_WHEEL` | in place of GPS or speaker | 14 | 14 | 32 | 9 |

\* D3 is the screen's reset pin on most screens. It is free with the Newxie (`-DPIN_RST=-1`). With another screen, wire its RST to 3V3 and use the same setting.
\** D5 is the extra button. Add `-DPIN_BTN2=-1` to free it. You can then change pages with the small BOOT button on the board or from the phone page.

These are suggestions: use any free pin and leave out what you don't have. `PIN_BAT` must be 1 to 10 on an ESP32-S3, 32 to 39 on a classic ESP32, and 0 to 4 on a C3. The XIAO ESP32C3 has few free pins: motion on 2 (D0) and 21 (D6) works, for more take the S3. Check the numbers printed on your own board, because copies differ.

## 3. Wire the screen and load the software
1. Wire the screen as in the README's wiring table. Keep the wires under 10 cm.
2. Connect the board to the computer by USB. **Don't connect the car's 5 V at the same time.**
3. Load it with `pio run -e pod -t upload`, using the setup that matches your parts. The README shows how to install the tools.
4. You should see a gear, `RC DRIVE` and the version number, then the home page. No picture or odd colours? See the README's notes under "Pick a board and a screen".

Get this far before you add extras. Then add them one at a time, and watch `pio device monitor` after each one.

## 4. Add the extras you chose
Unplug everything before you solder. All parts share one ground.

### Motion sensor
Connect VCC to 3V3, GND to GND, SDA and SCL to your two pins. Fix it flat and firmly to the chassis with the X arrow pointing forward. If the arrow has to point elsewhere, add `-DIMU_TURN=90` (arrow to the left), `180` or `270` (to the right).

Check: the monitor prints `motion sensor at 0x..`. Stand the car on level ground, open the trail page and hold the button until "Trail page reset" shows. Tip the nose up and the right side down: the picture must do the same. Leave the car still for two seconds after each switch-on.

### GPS
Use the supply voltage the maker gives. A 5 V module such as the TBS M10 takes its power from the 5 V regulator, or from the board's 5V pin while you test on USB. A 3.3 V module goes to 3V3. Join the grounds and connect the module's **TX** to `PIN_GPS`. Nothing goes to its RX. Before you connect TX, measure it against ground with the module powered: it must not be above 3.3 V. The antenna must face the sky, away from the motor, with no metal or carbon above it.

Check: the monitor prints `GPS talks at ..`. The first position outdoors can take a minute or more. Most modules send one position a second; for a fast car, set the module to 5 or 10 a second with the maker's tool or u-blox u-center. GPS is a few metres off at best, so use a wheel sensor for speed at crawling pace.

With a GPS fitted, the dash also records your runs. After the first drive, open the Run page: it must show the line you drove. Then hold the button there and save the run on your phone, as the README explains under "Recorded runs". Saving to the board's memory can make the picture or sound hiccup for a moment every 10 seconds; please report it if it bothers you. To leave recording out, add `-DRUN_LOG=0`.

### Battery voltage
**Never connect the battery straight to the board.** Wire 100k from battery plus to the pin, 10k from the pin to ground, and the 100 nF capacitor next to the 10k. With these values up to 6S is within range. Put the 100k at the battery end of the wire, so a rubbed-through wire can't short the pack.

Check **before** you connect the pin: measure across the 10k with a multimeter. It must read about one eleventh of the battery, so 1.15 V for a full 3S. If the dash shows a slightly wrong voltage, adjust `-DBAT_RATIO=11.0`. Set `-DBAT_CELLS=3` if it guesses your cell count wrong. The warning comes at 3.4 V a cell for LiPo. It doesn't cut the power, so keep your ESC's own cut-off on.

### Speaker
Wire: pin, 1k resistor, then the amplifier's A+. Put the 10 nF capacitor from A+ to ground and join A- to ground. The amplifier's power comes from the 5 V regulator, not from the board's 3V3. Both speaker wires go to the amplifier only, never to ground. Start with the little volume screw turned well down.

A MAX98357A amplifier works too and needs no filter, but takes three pins: `PIN_SPK` to DIN, `PIN_SPK_BCLK` to BCLK, `PIN_SPK_LRC` to LRC.

A bare speaker sounds thin: it needs a small sealed space behind it, or buy one that has its own case. For wet use, look for an IP67 type. That rating often covers only the front, so seal the back and the wires yourself. An example is the Same Sky CES-361811-18PM-67 (sealed case, 8 ohm, 1 W, IP67 on the front). Tiny speakers can't make deep notes, so expect a raspy engine rather than a rumble.

The engine only sounds when the dash gets a throttle signal, or speed from the car's GPS or wheel sensor.

### Wheel speed
Glue the magnet to a wheel or the driveshaft, and fix the switch 2 to 4 mm away. Connect its output to `PIN_WHEEL`. Measure how far the car rolls for one pulse and set it in millimetres: `-DWHEEL_MM=314`. Spinning wheels count as speed.

### Throttle
See the README's wiring notes. It drives the engine sound and the throttle bar.

## 5. Fit it in the car
1. Set the regulator to 5.0 V and **measure it before** you connect the board.
2. Unplug USB, then connect the regulator to the board's 5V and GND.
3. Keep wires away from the motor, gears and driveshafts, and leave slack at the steering and suspension.
4. For wet use, coat the boards with conformal coating. Keep it off the USB socket, buttons, screen face, GPS antenna and speaker. This makes it splash resistant, not waterproof.

## 6. Final check
- The start screen shows the right version.
- Every reading you fitted has a value. `--` means no signal from that part.
- The battery voltage agrees with a multimeter.
- Lift the wheels off the ground and try the throttle. The dash must not restart. If it does, the 5 V supply is too weak.
- Drive a short lap, then check that nothing is hot or loose.

## If something is wrong
| You see | Try |
|---|---|
| `--` on the trail page | Swap SDA and SCL, check 3V3, read the monitor |
| Roll and pitch swapped or reversed | Set `IMU_TURN`, then set level again |
| No GPS position | Go outdoors, check that TX goes to `PIN_GPS`, wait two minutes |
| The Run page is missing | It only shows with `PIN_GPS` set and without `-DRUN_LOG=0` |
| "Storage problem" on the Run page | Load the software again over USB, so the board gets its storage area |
| The phone can't open the runs page | Stay on the dash's Wi-Fi when the phone warns about no internet, and type `http://` in front of the address |
| Hiss or whine from the speaker | Turn the screw on the amplifier down, shorten the wire to A+, use a cleaner 5 V supply |
| No sound at all | Check that volume isn't 0 on the phone page, then press Horn there |
| The build stops with "Two things share one pin" | Move one, or switch it off with `-1` |
