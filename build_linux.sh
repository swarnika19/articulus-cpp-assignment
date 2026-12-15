#!/bin/sh
# Linux/macOS build (needs cmake, a C++11 compiler, freeglut + GLU dev packages).
set -e
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/UnitTests
echo "Run ./build/Problem1 or ./build/Problem2"
