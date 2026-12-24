#!/bin/sh
# Compileaza nucleul in WebAssembly si il pune intr-o singura pagina: Web/zglobi.html
# Are nevoie doar de:  pip install ziglang
set -e
cd "$(dirname "$0")/.."
mkdir -p build
EXPORTS=""
for f in $(grep -o 'zg_[a-z_]*(' Core/zglobi.h | tr -d '(' | sort -u) malloc free; do EXPORTS="$EXPORTS -Wl,--export=$f"; done
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -std=c++17 -O2 -ffast-math -fno-exceptions -fno-rtti -s \
  $EXPORTS -o build/zglobi.wasm Core/physics.cpp Core/render.cpp Core/audio.cpp Core/game.cpp Core/view.cpp
python3 - <<'P'
import base64
t = open("Web/template.html", encoding="utf-8").read()
w = base64.b64encode(open("build/zglobi.wasm", "rb").read()).decode()
open("Web/zglobi.html", "w", encoding="utf-8").write(t.replace("@@WASM@@", w))
P
ls -la build/zglobi.wasm Web/zglobi.html
