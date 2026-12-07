#!/bin/bash
# Simulacao da trilha de nos: ./sim_routes.sh [trilhas] [region|-1]
set -e
cd "$(dirname "$0")"
mkdir -p build
INC_AJ="$HOME/Arduino/libraries/ArduinoJson/src"
[ -d "$INC_AJ" ] || INC_AJ="../sim/third_party/ArduinoJson/src"
g++ -std=c++17 -O2 -include win_compat.h -I shim -I "$INC_AJ" -o build/sim_routes sim_routes.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp ../walltime.cpp
./build/sim_routes "$@"
