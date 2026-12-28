# Contributing

This is a work in progress and all contributions are welcome. You don't need to write code to help.

## Most useful right now
- **Test on real hardware.** Nothing has run on a board yet. Say which board and screen you used, whether the colours and position were right, and the frame rate the serial monitor prints.
- **Test the iPhone link:** time, music, messages and calls.
- **Test the Android link** with Gadgetbridge: the same, plus directions.
- **Add a board or screen:** one line of pins or one line of screen settings in `src/board.h`, plus a setup in `platformio.ini`.

## Versions
`main` always holds the latest work. For a release, set the number in `src/version.h`, move the "Unreleased" lines in `CHANGELOG.md` under that number, run the tests, and tag the commit `v` plus the number.

## How
Open an issue for ideas, problems and test results, with photos if you can. For changes, open a pull request that covers one thing.

Before a pull request, run:
```
sh tools/test.sh
sh tools/build_web.sh && node sim/web_test.mjs
.venv\Scripts\pio run -e pod
```
Add a line under "Unreleased" in [CHANGELOG.md](CHANGELOG.md). Say what you tested on real hardware and what you didn't. Please don't copy the logos, icons or screen layouts of other companies' car systems or navigation apps, or add files from kits you bought.

By contributing you agree that your work is shared under this project's licence, GPL-3.0-or-later. You keep the copyright in what you wrote. Only offer work that is yours to give.
