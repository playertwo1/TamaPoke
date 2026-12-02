#!/bin/bash
# comprobacion rapida de sintaxis del sketch generado (uso interno mientras se desarrolla el simulador)
export PATH=/c/msys64/ucrt64/bin:$PATH
cd "$(dirname "$0")/.."
python sim/gen_sketch.py . sim/build/sketch.cpp >/dev/null
g++ -std=gnu++17 -fsyntax-only -w -DTAMAPOKE_SIM -Isim/shim -Itest/shim -Isim/third_party/GFX_Library_for_Arduino/src -Isim/third_party/ArduinoJson/src -I. "${@:-sim/build/sketch.cpp}" 2>&1
