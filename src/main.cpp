#include "AttendanceManager.hpp"
#include "ConsoleUI.hpp"
#include "Exceptions.hpp"
#include <iostream>
#include <string>

namespace {

void printUsage(const char* progName) {
    std::cout << "Student Attendance Manager (C++ OOP Project)\n\n"
              << "Usage:\n"
              << "  " << progName << "            Launch interactive menu-driven console application\n"
              << "  " << progName << " --demo     Run automated OOP showcase, analytics & report export\n"
              << "  " << progName << " --seed     Reset data/ folder with realistic sample dataset\n"
              << "  " << progName << " --help     Show this help message\n";
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        sam::AttendanceManager manager("data");

        if (argc > 1) {
            const std::string arg = argv[1];
            if (arg == "--help" || arg == "-h") {
                printUsage(argv[0]);
                return 0;
            }
            if (arg == "--seed") {
                manager.seedDemoData();
                manager.saveToDisk();
                std::cout << "[OK] Sample dataset seeded into data/ successfully.\n";
                return 0;
            }
            if (arg == "--demo") {
                sam::ConsoleUI ui(manager);
                ui.runDemoShowcase();
                return 0;
            }
            std::cerr << "Unknown option: " << arg << "\n\n";
            printUsage(argv[0]);
            return 1;
        }

        if (!manager.loadFromDisk()) {
            manager.seedDemoData();
            manager.saveToDisk();
            std::cout << "[Info] Initialized data/ with sample university dataset for first-time launch.\n";
        }

        sam::ConsoleUI ui(manager);
        ui.runInteractiveLoop();
        return 0;
    } catch (const sam::AttendanceException& ex) {
        std::cerr << "[Fatal Domain Error] " << ex.what() << "\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "[Fatal Unexpected Error] " << ex.what() << "\n";
        return 1;
    }
}
