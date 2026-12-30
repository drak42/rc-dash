#!/bin/sh
# Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
# Build and run the PC tests, all screen sizes at once, then make contact sheets in sim/out
cd "$(dirname "$0")/.." && mkdir -p sim/out && PY=${PY:-.venv/Scripts/python}
C="$PY -m ziglang c++ -O2 -std=c++17 -Wall -Wextra -Isim/stub -fsanitize=undefined,bounds -fno-sanitize-recover=undefined"
Q=$(ls -d .pio/libdeps/*/LovyanGFX/src/lgfx/utility 2>/dev/null | head -1)
[ -n "$Q" ] || { echo "Run '$PY -m platformio pkg install -e pod' once first, the tests use its QR code file"; exit 1; }
$PY -m ziglang cc -O2 -c "$Q/lgfx_qrcode.c" -o sim/out/qr.o && $C -c src/dash.cpp -o sim/out/dash.o || exit 1
one(){ $C sim/$1.cpp sim/out/dash.o $3 -o sim/out/$2.exe && { [ $2 = shots2 ] || sim/out/$2.exe; }; }
rm -f sim/out/*.ppm; one shots shots2 & a=$!; one ios_test ios & b=$!; one android_test android & c=$!; one extras_test extras & d=$!; one track_test track sim/out/qr.o & e=$!
for p in $a $b $c $d $e; do wait $p || bad=1; done; [ -z "$bad" ] || exit 1
$PY -I -c "import xml.etree.ElementTree as E;r=E.parse('sim/out/run.gpx').getroot();n='{http://www.topografix.com/GPX/1/1}';p=r.findall(f'.//{n}trkpt');t=[x.find(n+'time').text for x in p];assert len(p)>150 and t==sorted(set(t));print('GPX file reads back,',len(p),'points')" || exit 1
r=0; for i in 0 1 2 3 4 5 6; do sim/out/shots2.exe sim/out $i > sim/out/log$i.txt 2>&1 & eval p$i=$!; done
for i in 0 1 2 3 4 5 6; do eval wait \$p$i || r=1; cat sim/out/log$i.txt; done
$PY -I - <<'P'
from PIL import Image,ImageDraw,ImageFont; import glob,re
for w,h,z in [(240,135,3),(160,80,3),(320,172,2),(240,240,2),(320,240,2),(160,128,3),(320,170,2)]:
    f=sorted(glob.glob(f'sim/out/[!T]*_{w}x{h}.ppm')); s=Image.new('RGB',(3*(w*z+8),(len(f)+2)//3*(h*z+8)),(90,90,90))
    for i,p in enumerate(f): s.paste(Image.open(p).resize((w*z,h*z),Image.NEAREST),((i%3)*(w*z+8),(i//3)*(h*z+8)))
    s.save(f'sim/out/sheet_{w}x{h}.png')
# one row for each colour theme
N=re.findall(r'^  \{"([^"]+)"',open('src/theme.h',encoding='utf-8').read(),re.M); V=['1','2','2n','3','4','5']; w,h,m=240,135,6; F=ImageFont.truetype('tools/fonts/Inter.ttf',20)
s=Image.new('RGB',(150+len(V)*(w+m),len(N)*(h+m)+m),(24,26,30)); d=ImageDraw.Draw(s)
for i,n in enumerate(N):
    d.text((12,m+i*(h+m)+h/2),n,(235,236,238),F,'lm')
    for j,v in enumerate(V): s.paste(Image.open(f'sim/out/T{i}_{v}_{w}x{h}.ppm'),(150+j*(w+m),m+i*(h+m)))
s.save('sim/out/themes.png',optimize=True)
P
rm -f sim/out/log?.txt; exit $r
