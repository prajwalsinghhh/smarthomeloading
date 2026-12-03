#pragma once

#include <string>
#include <vector>

struct Appliance {
    int id{};
    std::string name;
    int watts{};
    int priority{2}; // 1 = essential, 2 = medium, 3 = low
    bool on{false};
};

struct HomeState {
    std::vector<Appliance> appliances;
    int capacityWatts{3000};
    bool automaticMode{true};
    double elapsedHours{0.0};
    double energyWh{0.0};
    int peakWatts{0};
    int totalShed{0};
    int nextId{6};
    std::vector<int> history;
    std::vector<std::string> events;
};

class SmartHome {
public:
    static HomeState demoState();
    static int currentDemand(const HomeState& state);
    static int activeCount(const HomeState& state);
    static int essentialCount(const HomeState& state);
    static void recordDemand(HomeState& state);
    static void addEvent(HomeState& state, const std::string& message);
    static std::string runLoadShedding(HomeState& state);
    static std::string toggleAppliance(HomeState& state, int id);
    static std::string addAppliance(HomeState& state, const std::string& name, int watts, int priority, bool turnOn);
    static std::string removeAppliance(HomeState& state, int id);
    static std::string simulateHours(HomeState& state, double hours);
};
