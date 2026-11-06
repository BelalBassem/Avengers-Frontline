#!/bin/sh
set -eu
cd "$(dirname "$0")"

if ! command -v cmake >/dev/null 2>&1; then
    echo "CMake is required. Install it with: brew install cmake" >&2
    exit 1
fi

if command -v brew >/dev/null 2>&1; then
    cmake -S . -B build/cmake -DCMAKE_PREFIX_PATH="$(brew --prefix glfw)"
else
    cmake -S . -B build/cmake
fi
cmake --build build/cmake --parallel
cp build/cmake/Avengers_FrontLine build/Avengers_FrontLine
echo "Run: ./build/Avengers_FrontLine"
