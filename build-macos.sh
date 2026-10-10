#!/bin/sh
set -eu

cd "$(dirname "$0")"

if ! command -v brew >/dev/null 2>&1; then
    echo "Homebrew is required. Install it from https://brew.sh/" >&2
    exit 1
fi

glfw_prefix="$(brew --prefix glfw 2>/dev/null || true)"
if [ ! -f "$glfw_prefix/include/GLFW/glfw3.h" ]; then
    echo "GLFW is missing. Run: brew install glfw" >&2
    exit 1
fi

mkdir -p build
clang -Iinclude -c include/glad.c -o build/glad.o
clang++ -std=c++17 -Iinclude src/main.cpp build/glad.o \
    -L"$glfw_prefix/lib" -lglfw -framework OpenGL -o build/Template

echo "Built build/Template"
