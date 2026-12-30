# Phone messages
Bluetooth LE name `RC Dash`, service `7c5d0001-5b1e-4f0a-9d3e-52c0da5b0a10`, writable characteristic `7c5d0002-...`.
Text lines ending in `\n`, at most 255 characters, split over writes in any way. Lines it can't read are ignored. While the car's own GPS has a position, `G:` lines are ignored.

| Line | Meaning |
|---|---|
| `T:h,m` | time |
| `G:x,y,kmh,heading` | metres east and north of the first fix; heading in degrees, -1 = unknown |
| `B:percent` | phone battery |
| `L:kmh` | speed limit, 0 = none |
| `S:name` | current street |
| `M:title\|artist\|playing\|pos\|length` | music, seconds |
| `N:title\|text` | message banner |
| `D:turn\|distance\|text\|arrival` | real directions, `D:` alone ends them. Turn: 0 straight, 1 right, 2 slight right, 3 sharp right, 4 U-turn, 5 roundabout straight, 6 roundabout right, 7 roundabout back, 8 off the route, 9 finish, 10 unknown; minus = left |
| `V:n` | screen: 1 home, 2 maps, 3 music, 4 rig, 5 trail, 6 run (only with a GPS module fitted, or in the demo) |
| `O:lat,lon` | where 0,0 of the `G:` and `R:` lines is, so the car's own GPS fits the same streets |
| `A:percent` | sound volume, remembered |
| `E:0` or `E:1` | engine sound off or on, remembered |
| `K:0` or `K:1` | recording of runs off or on, remembered |
| `C:n` | colour theme, remembered: 0 Trail, 1 Daylight, 2 Midnight, 3 Neon, 4 Racing green, 5 High contrast, 6 your own (ignored until `P:` has set it) |
| `P:RRGGBB,...` | your own ten colours, remembered and shown at once: background, boxes, top bar, text, soft text, main, second, third, map land, map roads. Anything but exactly ten is ignored |
| `H:n` | play a tone: 1 horn, 2 message, 3 turn, 4 warning, 5 start, 6 click |
| `R:c` ... `R:class,x,y,x,y,...` ... `R:e` | streets: clear, lines (0 path, 1 street, 2 main), done; up to 420 pieces |

Recorded runs can't be fetched, deleted or shared by any message. That needs the button on the dash.

## Gadgetbridge (Android)
The dash also offers the Nordic UART service (`6e400001-b5a3-f393-e0a9-e50e24dcca9e`) and reads the text Gadgetbridge sends to Bangle.js: `setTime(..)` and `GB({..})` with `t` = `notify`, `call`, `musicinfo`, `musicstate`, `nav`, `gps` and `is_gps_active`. `src/android.h` turns these into the lines above. While the phone page sends positions, Gadgetbridge's positions are ignored.
