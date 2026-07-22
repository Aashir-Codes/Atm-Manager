#!/usr/bin/env bash
# Bank CrownLedger - Linux build script
# Builds both apps directly with g++ (no CMake needed).
#   ./build.sh          build both
#   ./build.sh console  build console app only
#   ./build.sh gui      build raylib GUI only
#   ./build.sh run      build + run the GUI
set -e
cd "$(dirname "$0")"

CXX=${CXX:-g++}
FLAGS="-std=c++17 -O2 -Wall"
# raylib static link needs the system libs it depends on
RAYLIBS="-lraylib -lm -lpthread -ldl -lrt -lX11"

build_console() {
    echo ">> building AtmManager (console)"
    $CXX $FLAGS AtmManager.cpp atm_logic.cpp -o AtmManager
}

build_gui() {
    echo ">> building AtmRaylib (gui)"
    $CXX $FLAGS AtmRaylib.cpp atm_logic.cpp -o AtmRaylib $RAYLIBS
}

case "${1:-all}" in
    console) build_console ;;
    gui)     build_gui ;;
    run)     build_gui; echo ">> running"; ./AtmRaylib ;;
    all)     build_console; build_gui ;;
    *) echo "usage: ./build.sh [all|console|gui|run]"; exit 1 ;;
esac

echo ">> done"
