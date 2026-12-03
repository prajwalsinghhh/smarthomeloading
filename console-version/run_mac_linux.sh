#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Appliance.cpp src/SmartHome.cpp -o smart_home_simulator
./smart_home_simulator
