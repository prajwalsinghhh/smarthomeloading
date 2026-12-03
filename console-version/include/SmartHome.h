#ifndef SMART_HOME_H
#define SMART_HOME_H

#include "Appliance.h"
#include <string>
#include <vector>

class SmartHome {
private:
    std::vector<Appliance> appliances;
    double capacityWatts;
    bool automaticMode;
    double elapsedHours;
    double totalEnergyKWh;
    double peakDemandWatts;
    int nextId;
    std::vector<std::string> eventLog;

    Appliance* findAppliance(int id);
    const Appliance* findAppliance(int id) const;
    Appliance* findSheddingCandidate();
    void logEvent(const std::string& message);
    void applyLoadManagement();
    void restoreEligibleAppliances();

public:
    explicit SmartHome(double capacity = 3000.0);

    double getCapacityWatts() const;
    double getCurrentDemandWatts() const;
    double getPeakDemandWatts() const;
    double getElapsedHours() const;
    double getTotalEnergyKWh() const;
    bool isAutomaticMode() const;

    void displayDashboard() const;
    void displayAppliances() const;
    void displayReport() const;
    int addAppliance(const std::string& name, double watts, Priority priority, bool initiallyOn);
    bool removeAppliance(int id);
    bool toggleAppliance(int id);
    bool changePriority(int id, Priority priority);
    bool setCapacity(double watts);
    void setAutomaticMode(bool enabled);
    bool advanceSimulation(double hours);
    bool saveReport(const std::string& filename) const;
};

#endif
