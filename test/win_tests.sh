#!/bin/bash
# Suite de tests sin WSL (Windows + MSYS2 ucrt64): bash test/win_tests.sh   (Git Bash)
# Deja test/build/win_run.log; la ultima linea util es "N tests, ... N passed, 0 failed". Sin test_walltime (POSIX).
cd "$(dirname "$0")"
export PATH="/c/msys64/ucrt64/bin:$PATH"
mkdir -p build
SRCS=$(sed -n '/^SOURCES/,/^$/p' Makefile | tr -d '\' | sed 's/^SOURCES *:=//' | tr ' ' '\n' | grep -E '\.cpp$' | grep -v test_walltime | sed 's#\$(SRC_DIR)#..#' | tr '\n' ' ')
g++ -std=c++17 -O1 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/win_tests.exe $SRCS > build/win_build.log 2>&1 || { grep -m5 error build/win_build.log; echo "BUILD FAILED"; exit 1; }
./build/win_tests.exe > build/win_run.log 2>&1
tail -4 build/win_run.log
