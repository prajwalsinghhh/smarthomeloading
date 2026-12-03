#include "SmartHome.h"

#include <algorithm>
#include <cmath>
#include <sstream>

HomeState SmartHome::demoState() {
    HomeState state;
    state.appliances = {
        {1, "Refrigerator", 500, 1, true},
        {2, "Air Conditioner", 1500, 2, true},
        {3, "Television", 200, 3, true},
        {4, "Water Heater", 1500, 3, true},
        {5, "Lights", 100, 1, true}
    };
    state.nextId = 6;
    state.history = {1750, 2100, 1850, 2600, 3200, 3800};
    state.peakWatts = 3800;
    state.events = {
        "Demo household loaded with five active appliances.",
        "Peak demand is above the configured 3,000 W limit."
    };
    return state;
}

int SmartHome::currentDemand(const HomeState& state) {
    int total = 0;
    for (const auto& appliance : state.appliances) {
        if (appliance.on) total += appliance.watts;
    }
    return total;
}

int SmartHome::activeCount(const HomeState& state) {
    return static_cast<int>(std::count_if(state.appliances.begin(), state.appliances.end(),
        [](const Appliance& a) { return a.on; }));
}

int SmartHome::essentialCount(const HomeState& state) {
    return static_cast<int>(std::count_if(state.appliances.begin(), state.appliances.end(),
        [](const Appliance& a) { return a.on && a.priority == 1; }));
}

void SmartHome::recordDemand(HomeState& state) {
    const int demand = currentDemand(state);
    state.peakWatts = std::max(state.peakWatts, demand);
    state.history.push_back(demand);
    if (state.history.size() > 12) state.history.erase(state.history.begin());
}

void SmartHome::addEvent(HomeState& state, const std::string& message) {
    state.events.push_back(message);
    if (state.events.size() > 8) state.events.erase(state.events.begin());
}

std::string SmartHome::runLoadShedding(HomeState& state) {
    int demand = currentDemand(state);
    if (demand <= state.capacityWatts) {
        const std::string message = "No load shedding required. Demand is within capacity.";
        addEvent(state, message);
        recordDemand(state);
        return message;
    }

    std::vector<Appliance*> candidates;
    for (auto& appliance : state.appliances) {
        // Essential loads (priority 1) are protected by the automatic algorithm.
        if (appliance.on && appliance.priority > 1) candidates.push_back(&appliance);
    }

    // Shed lowest-priority loads first; for equal priority, shed the largest load first.
    std::sort(candidates.begin(), candidates.end(), [](const Appliance* a, const Appliance* b) {
        if (a->priority != b->priority) return a->priority > b->priority;
        return a->watts > b->watts;
    });

    std::vector<std::string> switchedOff;
    for (Appliance* appliance : candidates) {
        if (demand <= state.capacityWatts) break;
        appliance->on = false;
        demand -= appliance->watts;
        ++state.totalShed;
        switchedOff.push_back(appliance->name);
    }

    std::ostringstream message;
    if (demand <= state.capacityWatts) {
        message << "Load shedding complete. Switched OFF: ";
        for (std::size_t i = 0; i < switchedOff.size(); ++i) {
            if (i) message << ", ";
            message << switchedOff[i];
        }
        message << ". Demand is now " << demand << " W.";
    } else {
        message << "Some overload remains (" << demand << " W). All non-essential active loads were shed; "
                << "essential appliances were protected.";
    }

    addEvent(state, message.str());
    recordDemand(state);
    return message.str();
}

std::string SmartHome::toggleAppliance(HomeState& state, int id) {
    for (auto& appliance : state.appliances) {
        if (appliance.id == id) {
            appliance.on = !appliance.on;
            std::string message = appliance.name + (appliance.on ? " switched ON." : " switched OFF.");
            addEvent(state, message);
            if (state.automaticMode && currentDemand(state) > state.capacityWatts) {
                message += " " + runLoadShedding(state);
            } else {
                recordDemand(state);
            }
            return message;
        }
    }
    return "Appliance was not found.";
}

std::string SmartHome::addAppliance(HomeState& state, const std::string& name, int watts, int priority, bool turnOn) {
    if (name.empty() || name.size() > 32) return "Enter an appliance name (1 to 32 characters).";
    if (watts < 1 || watts > 20000) return "Power must be between 1 W and 20,000 W.";
    if (priority < 1 || priority > 3) return "Choose a valid priority.";
    if (state.appliances.size() >= 30) return "The demo supports up to 30 appliances.";

    state.appliances.push_back({state.nextId++, name, watts, priority, turnOn});
    std::string message = name + " added to the household" + (turnOn ? " and switched ON." : " (OFF)." );
    addEvent(state, message);
    if (turnOn && state.automaticMode && currentDemand(state) > state.capacityWatts) {
        message += " " + runLoadShedding(state);
    } else {
        recordDemand(state);
    }
    return message;
}

std::string SmartHome::removeAppliance(HomeState& state, int id) {
    const auto it = std::find_if(state.appliances.begin(), state.appliances.end(),
        [id](const Appliance& a) { return a.id == id; });
    if (it == state.appliances.end()) return "Appliance was not found.";
    const std::string name = it->name;
    state.appliances.erase(it);
    const std::string message = name + " removed from the household.";
    addEvent(state, message);
    recordDemand(state);
    return message;
}

std::string SmartHome::simulateHours(HomeState& state, double hours) {
    if (!std::isfinite(hours) || hours <= 0.0 || hours > 24.0) {
        return "Simulation duration must be greater than 0 and no more than 24 hours.";
    }
    const int demand = currentDemand(state);
    state.energyWh += static_cast<double>(demand) * hours;
    state.elapsedHours += hours;
    state.peakWatts = std::max(state.peakWatts, demand);
    std::ostringstream message;
    message.setf(std::ios::fixed);
    message.precision(2);
    message << "Simulated " << hours << " hours at " << demand << " W. Added "
            << (static_cast<double>(demand) * hours / 1000.0) << " kWh to the energy report.";
    addEvent(state, message.str());
    recordDemand(state);
    return message.str();
}
