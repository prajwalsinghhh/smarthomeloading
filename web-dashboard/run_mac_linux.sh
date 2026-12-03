#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
CXX="${CXX:-g++}"
"$CXX" -std=c++17 -O2 -pthread -Wall -Wextra -Wpedantic -Iinclude \
  src/main.cpp src/SmartHome.cpp src/HtmlRenderer.cpp src/HttpServer.cpp \
  -o build/gridwise-server
PORT="${PORT:-8080}" ./build/gridwise-server
