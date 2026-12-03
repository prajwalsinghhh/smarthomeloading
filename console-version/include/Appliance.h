#ifndef APPLIANCE_H
#define APPLIANCE_H

#include <string>

enum class Priority {
    Low = 1,
    Medium = 2,
    High = 3,
    Essential = 4
};

std::string priorityToString(Priority priority);

class Appliance {
private:
    int id;
    std::string name;
    double powerWatts;
    Priority priority;
    bool requestedOn;
    bool isOn;
    bool shedBySystem;
    double energyKWh;

public:
    Appliance(int applianceId, const std::string& applianceName,
              double watts, Priority appliancePriority, bool initiallyOn = false);

    int getId() const;
    const std::string& getName() const;
    double getPowerWatts() const;
    Priority getPriority() const;
    bool isRequestedOn() const;
    bool isOnNow() const;
    bool wasShedBySystem() const;
    double getEnergyKWh() const;

    void setPriority(Priority newPriority);
    void requestOn();
    void requestOff();
    void turnOffBySystem();
    void restoreBySystem();
    void addEnergy(double hours);
    std::string getStatus() const;
};

#endif
