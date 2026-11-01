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
# Keep the existing VS Code launch configuration working.
cp build/cmake/Template build/Template
echo "Run: ./build/Template"
