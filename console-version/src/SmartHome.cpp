#include "SmartHome.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
std::string makeTimeLabel(double hours) {
    const int totalMinutes = static_cast<int>(hours * 60.0 + 0.5);
    const int hourPart = totalMinutes / 60;
    const int minutePart = totalMinutes % 60;

    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << hourPart
        << ':' << std::setw(2) << minutePart;
    return out.str();
}
}

SmartHome::SmartHome(double capacity)
    : capacityWatts(capacity), automaticMode(false), elapsedHours(0.0),
      totalEnergyKWh(0.0), peakDemandWatts(0.0), nextId(1) {
    // A ready-made scenario makes the first demonstration quick.
    addAppliance("Refrigerator", 500.0, Priority::Essential, true);
    addAppliance("Air Conditioner", 1500.0, Priority::Medium, true);
    addAppliance("Television", 200.0, Priority::Low, true);
    addAppliance("Water Heater", 1500.0, Priority::Low, true);
    addAppliance("Lights", 100.0, Priority::High, true);

    peakDemandWatts = getCurrentDemandWatts();
    logEvent("Demo household loaded. All five sample appliances are ON.");
}

double SmartHome::getCapacityWatts() const { return capacityWatts; }
double SmartHome::getCurrentDemandWatts() const {
    double demand = 0.0;
    for (const Appliance& appliance : appliances) {
        if (appliance.isOnNow()) demand += appliance.getPowerWatts();
    }
    return demand;
}
double SmartHome::getPeakDemandWatts() const { return peakDemandWatts; }
double SmartHome::getElapsedHours() const { return elapsedHours; }
double SmartHome::getTotalEnergyKWh() const { return totalEnergyKWh; }
bool SmartHome::isAutomaticMode() const { return automaticMode; }

Appliance* SmartHome::findAppliance(int id) {
    for (Appliance& appliance : appliances) {
        if (appliance.getId() == id) return &appliance;
    }
    return nullptr;
}

const Appliance* SmartHome::findAppliance(int id) const {
    for (const Appliance& appliance : appliances) {
        if (appliance.getId() == id) return &appliance;
    }
    return nullptr;
}

void SmartHome::logEvent(const std::string& message) {
    eventLog.push_back("[" + makeTimeLabel(elapsedHours) + "] " + message);
}

int SmartHome::addAppliance(const std::string& name, double watts,
                            Priority priority, bool initiallyOn) {
    if (name.empty() || watts <= 0.0) return -1;

    const int id = nextId++;
    appliances.emplace_back(id, name, watts, priority, initiallyOn);
    logEvent("Added appliance: " + name + ".");

    if (initiallyOn) {
        peakDemandWatts = std::max(peakDemandWatts, getCurrentDemandWatts());
        applyLoadManagement();
    }
    return id;
}

bool SmartHome::removeAppliance(int id) {
    for (auto it = appliances.begin(); it != appliances.end(); ++it) {
        if (it->getId() == id) {
            const std::string name = it->getName();
            appliances.erase(it);
            logEvent("Removed appliance: " + name + ".");
            applyLoadManagement();
            return true;
        }
    }
    return false;
}

bool SmartHome::toggleAppliance(int id) {
    Appliance* appliance = findAppliance(id);
    if (appliance == nullptr) return false;

    const std::string name = appliance->getName();
    if (appliance->isOnNow() || appliance->wasShedBySystem()) {
        appliance->requestOff();
        logEvent("User switched OFF " + name + ".");
    } else {
        appliance->requestOn();
        logEvent("User requested ON for " + name + ".");
    }

    peakDemandWatts = std::max(peakDemandWatts, getCurrentDemandWatts());
    applyLoadManagement();
    return true;
}

bool SmartHome::changePriority(int id, Priority priority) {
    Appliance* appliance = findAppliance(id);
    if (appliance == nullptr) return false;

    appliance->setPriority(priority);
    logEvent("Priority changed for " + appliance->getName() + " to " +
             priorityToString(priority) + ".");
    applyLoadManagement();
    return true;
}

bool SmartHome::setCapacity(double watts) {
    if (watts <= 0.0) return false;
    capacityWatts = watts;
    logEvent("Power capacity set to " + std::to_string(static_cast<int>(watts)) + " W.");
    applyLoadManagement();
    return true;
}

void SmartHome::setAutomaticMode(bool enabled) {
    automaticMode = enabled;
    logEvent(automaticMode ? "Automatic load-shedding mode enabled."
                           : "Manual mode enabled.");
    if (automaticMode) applyLoadManagement();
}

Appliance* SmartHome::findSheddingCandidate() {
    Appliance* candidate = nullptr;

    for (Appliance& appliance : appliances) {
        if (!appliance.isOnNow() || !appliance.isRequestedOn() ||
            appliance.getPriority() == Priority::Essential) {
            continue;
        }

        if (candidate == nullptr ||
            static_cast<int>(appliance.getPriority()) < static_cast<int>(candidate->getPriority()) ||
            (appliance.getPriority() == candidate->getPriority() &&
             appliance.getPowerWatts() > candidate->getPowerWatts())) {
            candidate = &appliance;
        }
    }
    return candidate;
}

void SmartHome::restoreEligibleAppliances() {
    std::vector<Appliance*> candidates;
    for (Appliance& appliance : appliances) {
        if (appliance.wasShedBySystem() && appliance.isRequestedOn()) {
            candidates.push_back(&appliance);
        }
    }

    // Restore higher-priority appliances first. If priorities tie, restore
    // the appliance requiring less power first.
    std::sort(candidates.begin(), candidates.end(), [](const Appliance* a, const Appliance* b) {
        if (a->getPriority() != b->getPriority()) {
            return static_cast<int>(a->getPriority()) > static_cast<int>(b->getPriority());
        }
        return a->getPowerWatts() < b->getPowerWatts();
    });

    for (Appliance* appliance : candidates) {
        if (getCurrentDemandWatts() + appliance->getPowerWatts() <= capacityWatts) {
            appliance->restoreBySystem();
            logEvent("Automatically restored " + appliance->getName() + ".");
        }
    }
}

void SmartHome::applyLoadManagement() {
    if (automaticMode) {
        while (getCurrentDemandWatts() > capacityWatts) {
            Appliance* candidate = findSheddingCandidate();
            if (candidate == nullptr) {
                logEvent("Capacity still exceeded: only essential appliances remain ON.");
                break;
            }

            const std::string name = candidate->getName();
            const double watts = candidate->getPowerWatts();
            candidate->turnOffBySystem();
            logEvent("Load shed: " + name + " switched OFF (" +
                     std::to_string(static_cast<int>(watts)) + " W).");
        }

        if (getCurrentDemandWatts() <= capacityWatts) {
            restoreEligibleAppliances();
        }
    }

    peakDemandWatts = std::max(peakDemandWatts, getCurrentDemandWatts());
}

bool SmartHome::advanceSimulation(double hours) {
    if (hours <= 0.0) return false;

    const double demandBeforeStep = getCurrentDemandWatts();
    for (Appliance& appliance : appliances) {
        appliance.addEnergy(hours);
    }

    const double energyAdded = (demandBeforeStep / 1000.0) * hours;
    totalEnergyKWh += energyAdded;
    elapsedHours += hours;
    peakDemandWatts = std::max(peakDemandWatts, demandBeforeStep);

    std::ostringstream message;
    message << "Simulation advanced by " << std::fixed << std::setprecision(2)
            << hours << " hour(s); " << energyAdded << " kWh consumed.";
    logEvent(message.str());
    return true;
}

void SmartHome::displayAppliances() const {
    std::cout << "\nAPPLIANCE LIST\n";
    std::cout << std::left << std::setw(5) << "ID"
              << std::setw(22) << "Appliance"
              << std::right << std::setw(12) << "Power(W)"
              << std::setw(14) << "Priority"
              << std::setw(12) << "Status" << '\n';
    std::cout << std::string(65, '-') << '\n';

    for (const Appliance& appliance : appliances) {
        std::cout << std::left << std::setw(5) << appliance.getId()
                  << std::setw(22) << appliance.getName()
                  << std::right << std::setw(12) << std::fixed << std::setprecision(0)
                  << appliance.getPowerWatts()
                  << std::setw(14) << priorityToString(appliance.getPriority())
                  << std::setw(12) << appliance.getStatus() << '\n';
    }
    if (appliances.empty()) std::cout << "No appliances have been added.\n";
}

void SmartHome::displayDashboard() const {
    const double demand = getCurrentDemandWatts();
    const double usagePercent = capacityWatts > 0.0 ? (demand / capacityWatts) * 100.0 : 0.0;

    std::cout << "\n============================================================\n";
    std::cout << "             SMART HOME ENERGY MANAGER\n";
    std::cout << "       Load-Shedding and Peak-Demand Simulator\n";
    std::cout << "============================================================\n";
    std::cout << "Mode             : " << (automaticMode ? "AUTOMATIC" : "MANUAL") << '\n';
    std::cout << "Power capacity   : " << std::fixed << std::setprecision(0)
              << capacityWatts << " W\n";
    std::cout << "Current demand   : " << demand << " W\n";
    std::cout << "Peak demand      : " << peakDemandWatts << " W\n";
    std::cout << "Capacity usage   : " << std::setprecision(1) << usagePercent << "%\n";
    std::cout << "Energy consumed  : " << totalEnergyKWh << " kWh\n";
    std::cout << "Simulation time  : " << makeTimeLabel(elapsedHours) << "\n";

    if (demand > capacityWatts) {
        std::cout << "STATUS           : OVERLOAD! Demand exceeds capacity.\n";
        if (!automaticMode) {
            std::cout << "ACTION           : Enable automatic mode to shed low-priority loads.\n";
        }
    } else {
        std::cout << "STATUS           : NORMAL. Demand is within capacity.\n";
    }
    std::cout << "============================================================\n";
}

void SmartHome::displayReport() const {
    std::cout << "\n================ SIMULATION REPORT ================\n";
    std::cout << "Elapsed simulation time : " << makeTimeLabel(elapsedHours) << '\n';
    std::cout << "Configured capacity     : " << capacityWatts << " W\n";
    std::cout << "Current demand           : " << getCurrentDemandWatts() << " W\n";
    std::cout << "Peak demand recorded     : " << peakDemandWatts << " W\n";
    std::cout << "Total energy consumed    : " << std::fixed << std::setprecision(3)
              << totalEnergyKWh << " kWh\n";

    std::cout << "\nEnergy used by appliance:\n";
    std::cout << std::left << std::setw(23) << "Appliance"
              << std::right << std::setw(15) << "Energy (kWh)" << '\n';
    for (const Appliance& appliance : appliances) {
        std::cout << std::left << std::setw(23) << appliance.getName()
                  << std::right << std::setw(15) << appliance.getEnergyKWh() << '\n';
    }

    std::cout << "\nEvent history:\n";
    for (const std::string& event : eventLog) {
        std::cout << "  " << event << '\n';
    }
    std::cout << "===================================================\n";
}

bool SmartHome::saveReport(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) return false;

    file << "SMART HOME LOAD-SHEDDING AND PEAK-DEMAND SIMULATOR\n";
    file << "==================================================\n";
    file << "Mode: " << (automaticMode ? "Automatic" : "Manual") << '\n';
    file << "Simulation time: " << makeTimeLabel(elapsedHours) << '\n';
    file << "Power capacity: " << capacityWatts << " W\n";
    file << "Current demand: " << getCurrentDemandWatts() << " W\n";
    file << "Peak demand: " << peakDemandWatts << " W\n";
    file << "Total energy consumed: " << std::fixed << std::setprecision(3)
         << totalEnergyKWh << " kWh\n\n";

    file << "APPLIANCES\n";
    file << "ID,Name,Power_W,Priority,Status,Energy_kWh\n";
    for (const Appliance& appliance : appliances) {
        file << appliance.getId() << ',' << appliance.getName() << ','
             << appliance.getPowerWatts() << ','
             << priorityToString(appliance.getPriority()) << ','
             << appliance.getStatus() << ',' << appliance.getEnergyKWh() << '\n';
    }

    file << "\nEVENT HISTORY\n";
    for (const std::string& event : eventLog) file << event << '\n';
    return true;
}
