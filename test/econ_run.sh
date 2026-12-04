#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++17 -O1 -I shim -I "$HOME/Arduino/libraries/ArduinoJson/src" -o build/econ_week econ_week.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp ../walltime.cpp
for a in 0 6 12; do
  echo "ruta automatica = $a luchas/dia"
  ./build/econ_week -1 $a | grep -E "==|media"
done
