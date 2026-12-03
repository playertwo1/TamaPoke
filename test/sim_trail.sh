#!/bin/bash
# Simulacao da trilha de nos (docs/battle/FASE6-MAPA.md, secao 8): ./sim_trail.sh [trilhas]
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++17 -O2 -I shim -I $HOME/Arduino/libraries/ArduinoJson/src -o build/sim_trail sim_trail.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp ../walltime.cpp 2>&1 | grep error
./build/sim_trail "$@"
