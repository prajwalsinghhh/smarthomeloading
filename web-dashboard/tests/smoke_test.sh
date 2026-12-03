#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${PORT:-8899}"
cd "$ROOT"
mkdir -p build
g++ -std=c++17 -O2 -pthread -Wall -Wextra -Wpedantic -Iinclude \
  src/main.cpp src/SmartHome.cpp src/HtmlRenderer.cpp src/HttpServer.cpp \
  -o build/gridwise-server
PORT="$PORT" ./build/gridwise-server >build/test-server.log 2>&1 &
SERVER_PID=$!
cleanup() { kill "$SERVER_PID" 2>/dev/null || true; }
trap cleanup EXIT
for _ in $(seq 1 40); do
  if curl -fsS "http://127.0.0.1:${PORT}/healthz" >/dev/null; then break; fi
  sleep 0.1
done
curl -fsS "http://127.0.0.1:${PORT}/healthz" | grep -q '"status":"ok"'
curl -fsS "http://127.0.0.1:${PORT}/" | grep -q '3800 <small>W</small>'
echo "Gridwise smoke test passed."
