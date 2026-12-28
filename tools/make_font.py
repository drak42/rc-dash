# Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
"""Bake Inter (OFL) into 4-bit anti-aliased bitmaps: python tools/make_font.py"""
import os
from PIL import Image, ImageDraw, ImageFont
here=os.path.dirname(os.path.abspath(__file__)); SIZES=[8,9,10,11,13,15,18,22,28,36]
out=['// Made by tools/make_font.py from Inter (SIL Open Font License, see tools/fonts/Inter-OFL.txt)','#pragma once','#include <stdint.h>','struct Glyph{uint32_t off;uint8_t w,h;int8_t x,y;uint8_t adv4;};','struct Font{uint8_t size,asc;const Glyph*g;const uint8_t*bits;};']; tab=[]
for s in SIZES:
    f=ImageFont.truetype(here+'/fonts/Inter.ttf',s); f.set_variation_by_axes([14 if s<20 else 28,650 if s<12 else 600]); asc=f.getmetrics()[0]; bits=[];gl=[]
    for c in range(32,127):
        l,t,r,b=f.getbbox(chr(c)); w,h=max(0,r-l),max(0,b-t); px=[]
        if w and h: im=Image.new('L',(w,h)); ImageDraw.Draw(im).text((-l,-t),chr(c),font=f,fill=255); px=[(v+8)//17 for v in im.tobytes()]
        gl.append(f'{{{len(bits)},{w},{h},{l},{t},{min(255,round(f.getlength(chr(c))*4))}}}'); px+= [0]*(len(px)%2); bits+=[px[i]<<4|px[i+1] for i in range(0,len(px),2)]
    out+=[f'static const uint8_t fb{s}[]={{{",".join(map(str,bits))}}};',f'static const Glyph fg{s}[]={{{",".join(gl)}}};']; tab.append(f'{{{s},{asc},fg{s},fb{s}}}')
out.append(f'static const Font FONTS[]={{{",".join(tab)}}};\nstatic const int NFONTS={len(SIZES)};')
open(here+'/../src/font_data.h','w').write('\n'.join(out)); print('font ok',os.path.getsize(here+'/../src/font_data.h'))
