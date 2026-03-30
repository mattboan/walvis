#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
echo "Compiling..."
g++ -std=c++17 -O2 -Isrc \
	src/main.cpp \
	src/core/*.cpp \
	src/visualizers/*.cpp \
	-o build/walvis \
	-lglfw -lGLEW -lGL -lX11 -ldl -pthread
echo "Built: build/walvis"
