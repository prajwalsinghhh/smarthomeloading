# Smart Home Load-Shedding and Peak-Demand Simulator

A C++17 console project that models household electricity demand, detects overloads, and automatically switches off lower-priority appliances when automatic mode is enabled.

## Features

- Add, remove, and switch household appliances ON/OFF.
- Assign Low, Medium, High, or Essential priority to each appliance.
- Monitor current demand, configured power capacity, peak demand, and capacity usage.
- Automatic load shedding: low-priority appliances are switched off first. When priorities tie, the higher-wattage appliance is selected first.
- Essential appliances are protected from automatic shedding.
- Automatically restore previously shed appliances when capacity becomes available, restoring higher-priority appliances first.
- Manual mode, where the program reports overload but does not switch appliances off automatically.
- Advance simulated time and calculate energy consumption in kWh.
- View and save a report containing appliance usage and event history.

## Requirements

- A C++17 compiler (GCC, Clang, or a recent Microsoft Visual C++ compiler).

## Compile with GCC or Clang

Open a terminal in the project folder and run:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Appliance.cpp src/SmartHome.cpp -o smart_home_simulator
```

Run on macOS/Linux:

```bash
./smart_home_simulator
```

Run on Windows (MinGW):

```powershell
smart_home_simulator.exe
```

## Suggested live demonstration

1. Start the program. The sample household has five appliances ON and a 3000 W capacity. Its initial demand is 3800 W, so the dashboard reports an overload in manual mode.
2. Choose menu option `7` to switch to automatic mode.
3. The simulator sheds the 1500 W water heater. Demand falls to 2300 W, below the 3000 W capacity. The refrigerator remains ON because it is marked Essential.
4. Choose menu option `8` and advance the simulation by `2` hours. The program calculates energy consumption from the appliances that are ON during that period.
5. Choose menu option `9` to show the detailed report, then option `10` to save it.
6. To demonstrate restoration, increase capacity or switch off another appliance. Appliances previously shed by the system can be restored when there is enough spare capacity.

## Priority rules

- Low: first category considered for shedding.
- Medium: considered after Low.
- High: considered after Medium.
- Essential: protected from automatic shedding.

Within the same priority, the appliance with the larger power rating is shed first. This is a simplified educational model, not a certified electrical protection system.

## Project structure

```text
SmartHomeLoadSheddingSimulator/
├── include/
│   ├── Appliance.h
│   └── SmartHome.h
├── src/
│   ├── Appliance.cpp
│   ├── SmartHome.cpp
│   └── main.cpp
└── README.md
```

## Limitations / possible extensions

- Power ratings are assumed to be constant while an appliance is ON.
- Energy is calculated from the simulated time and current appliance states; this is not connected to real electrical meters.
- The sample project uses a console interface and does not control physical appliances.
- Possible extensions include time-of-day tariffs, user-defined schedules, a demand graph, and persistent appliance configuration.
