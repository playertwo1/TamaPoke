#!/bin/sh
# Uso: wsl -d Ubuntu -- sh test/sim_moves.sh
set -e
cd "$(dirname "$0")"
AJ=$(ls -d "$HOME"/Documents/Arduino/libraries/ArduinoJson/src "$HOME"/Arduino/libraries/ArduinoJson/src ../sim/third_party/ArduinoJson/src 2>/dev/null | head -1)
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -I shim -I "$AJ" -o build/sim_moves sim_moves.cpp
./build/sim_moves
