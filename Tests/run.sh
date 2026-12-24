#!/bin/sh
# Testele nucleului; merg pe macOS si Linux.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
CXX=${CXX:-c++}
$CXX -std=c++17 -O2 -Wall -Wextra $SAN -o build/physics_test Tests/physics_test.cpp Core/physics.cpp
$CXX -std=c++17 -O2 -Wall -Wextra $SAN -o build/game_test Tests/game_test.cpp Core/*.cpp
./build/physics_test
./build/game_test "${1:-8}"
