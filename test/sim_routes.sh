#!/bin/bash
# Simulacao da trilha de nos: ./sim_routes.sh [trilhas] [--carry-between-trails]
set -e
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++17 -O2 -I shim -I "$HOME/Arduino/libraries/ArduinoJson/src" -o build/sim_routes sim_routes.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp ../walltime.cpp
./build/sim_routes "$@"
