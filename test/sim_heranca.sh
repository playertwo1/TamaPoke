#!/bin/sh
# Simulacion de equilibrio de la herencia 8.15 (test/sim_heranca.cpp). Windows: bash test/sim_heranca.sh (Git Bash, MSYS2 ucrt64 en el PATH)
set -e
cd "$(dirname "$0")"
export PATH="/c/msys64/ucrt64/bin:$PATH"
mkdir -p build
g++ -std=c++17 -O2 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/sim_heranca sim_heranca.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp
./build/sim_heranca
