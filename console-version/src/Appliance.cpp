#include "Appliance.h"

Appliance::Appliance(int applianceId, const std::string& applianceName,
                     double watts, Priority appliancePriority, bool initiallyOn)
    : id(applianceId), name(applianceName), powerWatts(watts),
      priority(appliancePriority), requestedOn(initiallyOn), isOn(initiallyOn),
      shedBySystem(false), energyKWh(0.0) {}

int Appliance::getId() const { return id; }
const std::string& Appliance::getName() const { return name; }
double Appliance::getPowerWatts() const { return powerWatts; }
Priority Appliance::getPriority() const { return priority; }
bool Appliance::isRequestedOn() const { return requestedOn; }
bool Appliance::isOnNow() const { return isOn; }
bool Appliance::wasShedBySystem() const { return shedBySystem; }
double Appliance::getEnergyKWh() const { return energyKWh; }

void Appliance::setPriority(Priority newPriority) {
    priority = newPriority;
}

void Appliance::requestOn() {
    requestedOn = true;
    isOn = true;
    shedBySystem = false;
}

void Appliance::requestOff() {
    requestedOn = false;
    isOn = false;
    shedBySystem = false;
}

void Appliance::turnOffBySystem() {
    isOn = false;
    shedBySystem = true;
}

void Appliance::restoreBySystem() {
    if (requestedOn && shedBySystem) {
        isOn = true;
        shedBySystem = false;
    }
}

void Appliance::addEnergy(double hours) {
    if (isOn) {
        energyKWh += (powerWatts / 1000.0) * hours;
    }
}

std::string Appliance::getStatus() const {
    if (shedBySystem) return "SHED";
    return isOn ? "ON" : "OFF";
}

std::string priorityToString(Priority priority) {
    switch (priority) {
        case Priority::Low: return "Low";
        case Priority::Medium: return "Medium";
        case Priority::High: return "High";
        case Priority::Essential: return "Essential";
    }
    return "Unknown";
}
