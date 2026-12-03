@echo off
cd /d "%~dp0"
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src\main.cpp src\Appliance.cpp src\SmartHome.cpp -o smart_home_simulator.exe
if errorlevel 1 pause & exit /b 1
smart_home_simulator.exe
pause
