# Changelog

Versions are `major.minor.patch`: patch for fixes, minor for new features, major when wiring, settings or phone messages stop working with older versions. Each version has a git tag such as `v0.1.0`. Versions below 1.0.0 are test versions.

## [Unreleased]

## [0.4.0] - 2026-12-31
Tested on a PC only, not on a real board or phone.

### Added
- Colour themes: Daylight, Midnight, Neon, Racing green and High contrast, beside the original, now called Trail. Hold the button on the home page to change, or pick one on the phone page
- Your own colours: choose ten on the phone page with a live preview and a warning when something is hard to read, and share them as text. Messages `C:` and `P:`
- Loading guide: how to get the software onto the ESP32, step by step, with a setup name for each board and help for when it fails
- Build guide: a complete list of parts, small components and tools. It now names the XIAO's antenna, which was missing
- Ready-made setups for the 1.3" or 1.54" square, 1.47" and 2.0" screens, so every supported screen has one

### Changed
- README, build guide and loading guide show the same screen table

## [0.3.0] - 2026-12-29
Tested on a PC only, not on a real board, GPS module or phone.

### Added
- Runs: with a GPS module fitted, the dash records each run by itself, with position, height, speed, tilt and battery voltage
- Run page: the line driven, distance, time and top speed. A red dot next to the clock shows that it is recording
- Get the runs as standard GPX files: hold the button on the Run page, join the dash's own Wi-Fi network and save them in the phone's browser. No app or internet needed
- Message `K:` and a switch on the phone page to turn recording off. `-DRUN_LOG=0` leaves it out completely
- README: all screen shapes, the wiring and renders of the printed case and boxes
- Build guide: a suggested GPS module, and a check of its output voltage

### Changed
- Boards with 4 MB flash now use one large program area and 1.9 MB for runs. Load this version over USB; settings are kept

### Fixed
- Wiring picture: it said to power every GPS from 3V3, but many modules need 5 V. Follow the voltage marked on yours

## [0.2.0] - 2026-12-29
Tested on a PC only, not on a real board, sensor or speaker.

### Added
- Trail page: roll, pitch, g-force and the highest values, with a warning when the truck has rolled over and the time spent in the air after a jump
- Motion sensor (LSM6DS3, LSM6DSO, LSM6DSOX, MPU6050, MPU6500, MPU9250), found by itself
- GPS module on the car for speed, direction and position. It wins over the phone's GPS
- Drive battery voltage with a low warning, and a wheel speed sensor
- Speaker: engine sound that follows the throttle, horn, message, turn and warning tones
- Every extra and every pin is your choice in `platformio.ini`; the build stops if two parts share a pin
- Build guide in `docs/BUILD.md`, and two setups with the extras switched on: `pod_full` and `esp32_full`
- Phone page: trail page, horn, volume and sound in the browser. New messages `O:`, `A:`, `E:` and `H:`

### Changed
- As soon as a real sensor or throttle signal is fitted, readings without a sensor show `--` instead of made-up values

## [0.1.0] - 2026-12-29
First public version. Tested on a PC only, not on a real board or phone.

### Added
- Home, map, music and gauge pages in seven tested screen sizes, 0.96 to 2.8 inch
- Ten ready board and screen setups for ESP32, ESP32-S3 and ESP32-C3
- iPhone link without an app: time, music, messages and calls
- Android link through Gadgetbridge: the same, plus turn-by-turn directions and GPS speed
- Phone page for real streets, and a simulator that runs in the browser
