#include "SmartHome.h"

#include <iostream>
#include <limits>
#include <string>

namespace {
void clearInputLine() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            clearInputLine();
            return value;
        }
        std::cout << "Please enter a whole number.\n";
        std::cin.clear();
        clearInputLine();
    }
}

double readDouble(const std::string& prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value > 0.0) {
            clearInputLine();
            return value;
        }
        std::cout << "Please enter a number greater than zero.\n";
        std::cin.clear();
        clearInputLine();
    }
}

Priority readPriority() {
    std::cout << "Select priority: 1. Low  2. Medium  3. High  4. Essential\n";
    while (true) {
        const int choice = readInt("Priority: ");
        switch (choice) {
            case 1: return Priority::Low;
            case 2: return Priority::Medium;
            case 3: return Priority::High;
            case 4: return Priority::Essential;
            default: std::cout << "Choose a value from 1 to 4.\n";
        }
    }
}

void displayMenu() {
    std::cout << "\nMENU\n"
              << " 1. View dashboard and appliances\n"
              << " 2. Switch an appliance ON/OFF\n"
              << " 3. Add an appliance\n"
              << " 4. Remove an appliance\n"
              << " 5. Change appliance priority\n"
              << " 6. Change power capacity\n"
              << " 7. Switch Automatic/Manual mode\n"
              << " 8. Advance simulation time\n"
              << " 9. View detailed simulation report\n"
              << "10. Save report to a file\n"
              << " 0. Exit\n";
}
}

int main() {
    SmartHome home(3000.0);

    std::cout << "\nWelcome! A sample smart home has been loaded.\n";
    std::cout << "The initial scenario deliberately exceeds the 3000 W capacity.\n";
    home.displayDashboard();
    home.displayAppliances();

    bool running = true;
    while (running) {
        displayMenu();
        const int choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1:
                home.displayDashboard();
                home.displayAppliances();
                break;

            case 2: {
                home.displayAppliances();
                const int id = readInt("Enter appliance ID: ");
                if (!home.toggleAppliance(id)) {
                    std::cout << "No appliance found with that ID.\n";
                } else {
                    home.displayDashboard();
                    home.displayAppliances();
                }
                break;
            }

            case 3: {
                std::string name;
                std::cout << "Enter appliance name: ";
                std::getline(std::cin, name);
                const double watts = readDouble("Enter power rating in watts: ");
                const Priority priority = readPriority();
                const int onChoice = readInt("Turn it on now? (1 = Yes, 0 = No): ");
                if (onChoice != 0 && onChoice != 1) {
                    std::cout << "Invalid ON/OFF choice. Appliance was not added.\n";
                    break;
                }
                const int id = home.addAppliance(name, watts, priority, onChoice == 1);
                if (id == -1) std::cout << "Could not add appliance. Check its name and power rating.\n";
                else std::cout << "Appliance added with ID " << id << ".\n";
                break;
            }

            case 4: {
                home.displayAppliances();
                const int id = readInt("Enter appliance ID to remove: ");
                std::cout << (home.removeAppliance(id) ? "Appliance removed.\n"
                                                        : "No appliance found with that ID.\n");
                break;
            }

            case 5: {
                home.displayAppliances();
                const int id = readInt("Enter appliance ID: ");
                const Priority priority = readPriority();
                std::cout << (home.changePriority(id, priority) ? "Priority updated.\n"
                                                                 : "No appliance found with that ID.\n");
                break;
            }

            case 6: {
                const double capacity = readDouble("Enter new capacity in watts: ");
                home.setCapacity(capacity);
                home.displayDashboard();
                break;
            }

            case 7:
                home.setAutomaticMode(!home.isAutomaticMode());
                std::cout << "Mode changed to " << (home.isAutomaticMode() ? "AUTOMATIC.\n" : "MANUAL.\n");
                home.displayDashboard();
                home.displayAppliances();
                break;

            case 8: {
                const double hours = readDouble("Advance simulation by how many hours? ");
                home.advanceSimulation(hours);
                std::cout << "Simulation time advanced.\n";
                home.displayDashboard();
                break;
            }

            case 9:
                home.displayReport();
                break;

            case 10: {
                std::string filename;
                std::cout << "Enter report filename (example: report.txt): ";
                std::getline(std::cin, filename);
                if (filename.empty()) filename = "smart_home_report.txt";
                if (home.saveReport(filename)) {
                    std::cout << "Report saved to " << filename << ".\n";
                } else {
                    std::cout << "Could not save the report. Check the filename and folder permissions.\n";
                }
                break;
            }

            case 0:
                running = false;
                std::cout << "Simulation closed. Thank you!\n";
                break;

            default:
                std::cout << "Invalid menu choice. Please try again.\n";
        }
    }

    return 0;
}
