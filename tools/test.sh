#!/bin/sh
# Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
# Build and run the PC tests, all screen sizes at once, then make contact sheets in sim/out
cd "$(dirname "$0")/.." && mkdir -p sim/out && PY=${PY:-.venv/Scripts/python}
$PY -m ziglang c++ -O2 -std=c++17 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=undefined sim/shots.cpp src/dash.cpp -o sim/out/shots2.exe || exit 1
$PY -m ziglang c++ -O2 -std=c++17 -Wall -Wextra -fsanitize=undefined,bounds -fno-sanitize-recover=undefined sim/ios_test.cpp src/dash.cpp -o sim/out/ios.exe && sim/out/ios.exe || exit 1
$PY -m ziglang c++ -O2 -std=c++17 -Wall -Wextra -fsanitize=undefined,bounds -fno-sanitize-recover=undefined sim/android_test.cpp src/dash.cpp -o sim/out/android.exe && sim/out/android.exe || exit 1
$PY -m ziglang c++ -O2 -std=c++17 -Wall -Wextra -fsanitize=undefined,bounds -fno-sanitize-recover=undefined sim/extras_test.cpp src/dash.cpp -o sim/out/extras.exe && sim/out/extras.exe || exit 1
r=0; for i in 0 1 2 3 4 5 6; do sim/out/shots2.exe sim/out $i > sim/out/log$i.txt 2>&1 & eval p$i=$!; done
for i in 0 1 2 3 4 5 6; do eval wait \$p$i || r=1; cat sim/out/log$i.txt; done
$PY -I - <<'P'
from PIL import Image; import glob
for w,h,z in [(240,135,3),(160,80,3),(320,172,2),(240,240,2),(320,240,2),(160,128,3),(320,170,2)]:
    f=sorted(glob.glob(f'sim/out/*_{w}x{h}.ppm')); s=Image.new('RGB',(3*(w*z+8),(len(f)+2)//3*(h*z+8)),(90,90,90))
    for i,p in enumerate(f): s.paste(Image.open(p).resize((w*z,h*z),Image.NEAREST),((i%3)*(w*z+8),(i//3)*(h*z+8)))
    s.save(f'sim/out/sheet_{w}x{h}.png')
P
rm -f sim/out/log?.txt; exit $r
