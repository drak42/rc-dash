#!/bin/sh
# Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
# Put the dash into one phone page: web/index.html
cd "$(dirname "$0")/.." && mkdir -p sim/out && PY=${PY:-.venv/Scripts/python}
$PY -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -O2 -std=c++17 -fno-exceptions -s sim/wasm.cpp src/dash.cpp -o sim/out/dash.wasm || exit 1
$PY -I -c "import base64;s=open('web/page.html',encoding='utf-8').read();open('web/index.html','w',encoding='utf-8',newline='\n').write(s.replace('@@WASM@@',base64.b64encode(open('sim/out/dash.wasm','rb').read()).decode()))" && ls -l sim/out/dash.wasm web/index.html
