// ==== VIVA NOTES ====
// File:   src/main.cpp
// What:   Console menu, session state, and wiring of every module.
// C++:    dynamic arrays (new[]/delete[]), stack arrays, references, switch,
//         std::string, enum class.
// Links:  Owns requests/elevators/results and calls Input, Generator,
//         Dispatch, Simulation, Comparison, WhatIf, and Report.
// ==== END VIVA NOTES ====

#include <iostream>
#include <limits>
#include <string>

#include "Comparison.h"
#include "Constants.h"
#include "Dispatch.h"
#include "Elevator.h"
#include "FloorUtils.h"
#include "InputUtils.h"
#include "Metrics.h"
#include "PassengerRequest.h"
#include "Report.h"
#include "RequestGenerator.h"
#include "RequestInput.h"
#include "Simulation.h"
#include "SimulationResult.h"
#include "WhatIf.h"

// Anonymous namespace = helpers with internal linkage. They are visible only
// inside this file, so they cannot clash with helpers in other modules.
namespace {

const char* strategyLabel(LiftLogic::DispatchStrategy strategy) {
    switch (strategy) {
        case LiftLogic::DispatchStrategy::RoundRobin:
            return "Round-robin";
        case LiftLogic::DispatchStrategy::DistanceOnly:
            return "Distance-only";
        case LiftLogic::DispatchStrategy::LiftLogicHeuristic:
            return "LiftLogic heuristic";
        default:
            return "Unknown strategy";
    }
}

const char* patternLabel(LiftLogic::TrafficPattern pattern) {
    switch (pattern) {
        case LiftLogic::TrafficPattern::Random:
            return "Random";
        case LiftLogic::TrafficPattern::MorningPeak:
            return "Morning peak";
        case LiftLogic::TrafficPattern::ClassChangeover:
            return "Class changeover";
        default:
            return "Unknown pattern";
    }
}

std::string promptForFilename(const std::string& prompt,
                              const std::string& fallback) {
    std::cout << prompt;
    std::string filename;
    if (!std::getline(std::cin, filename)) {
        std::cin.clear();
        return fallback;
    }

    filename = LiftLogic::trim(filename);
    return filename.empty() ? fallback : filename;
}

bool readIntInRange(const std::string& prompt, int minValue, int maxValue,
                    int& value) {
    std::cout << prompt;
    const LiftLogic::IntReadStatus status = LiftLogic::readIntegerLine(std::cin, value);

    if (status == LiftLogic::IntReadStatus::Eof) {
        std::cin.clear();
        std::cout << "\nInput closed. Returning to menu.\n\n";
        return false;
    }
    if (status == LiftLogic::IntReadStatus::Invalid) {
        std::cout << "\nInvalid input. Returning to menu.\n\n";
        return false;
    }

    if (value < minValue || value > maxValue) {
        std::cout << "\nPlease enter a value from " << minValue << " to "
                  << maxValue << ".\n\n";
        return false;
    }
    return true;
}

void printHeader() {
    std::cout << "==============================\n";
    std::cout << " LIFTLOGIC - ELEVATOR DISPATCH\n";
    std::cout << "==============================\n";
}

void printMenu() {
    std::cout << "1. Start new simulation\n";
    std::cout << "2. Enter passenger requests\n";
    std::cout << "3. Generate requests (random / morning peak / class change)\n";
    std::cout << "4. Select dispatch strategy\n";
    std::cout << "5. Run simulation and view elevator status\n";
    std::cout << "6. Compare strategies\n";
    std::cout << "7. What-if: 1, 2 or 3 elevators\n";
    std::cout << "8. Save report\n";
    std::cout << "9. Load previous report\n";
    std::cout << "0. Exit\n";
    std::cout << "Choice: ";
}

void resetElevators(LiftLogic::Elevator elevators[], int elevatorCount) {
    for (int i = 0; i < elevatorCount; ++i) {
        elevators[i].id = i + 1;
        elevators[i].lastPlannedFloor = 0; // Ground floor.
        elevators[i].freeAtTime = 0;
        elevators[i].queueSize = 0;
        elevators[i].totalMovement = 0;
        elevators[i].passengersServed = 0;
    }
}

void resetSession(LiftLogic::PassengerRequest requests[], int& requestCount,
                  LiftLogic::Elevator elevators[], int elevatorCount,
                  LiftLogic::SimulationResult results[3]) {
    requestCount = 0;
    resetElevators(elevators, elevatorCount);

    for (int i = 0; i < LiftLogic::MAX_REQUESTS; ++i) {
        requests[i] = LiftLogic::PassengerRequest();
    }
    for (int i = 0; i < 3; ++i) {
        results[i] = LiftLogic::SimulationResult();
    }

    std::cout << "\nNew simulation started.\n";
    std::cout << "Building floors: B, G, 1, 2, 3, 4, 5\n";
    std::cout << "Elevators configured: " << elevatorCount << "\n";
    std::cout << "Requests cleared. Enter or generate requests to continue.\n\n";
}

void selectStrategy(LiftLogic::DispatchStrategy& selectedStrategy) {
    std::cout << "\nSelect dispatch strategy:\n";
    std::cout << "1. Round-robin\n";
    std::cout << "2. Distance-only\n";
    std::cout << "3. LiftLogic heuristic\n";
    std::cout << "Current: " << strategyLabel(selectedStrategy) << "\n";
    std::cout << "Choice: ";

    int choice = -1;
    const LiftLogic::IntReadStatus status =
        LiftLogic::readIntegerLine(std::cin, choice);
    if (status == LiftLogic::IntReadStatus::Eof) {
        std::cin.clear();
        std::cout << "\nInput closed. Keeping current strategy.\n\n";
        return;
    }
    if (status == LiftLogic::IntReadStatus::Invalid) {
        std::cout << "\nInvalid input. Keeping current strategy.\n\n";
        return;
    }

    switch (choice) {
        case 1:
            selectedStrategy = LiftLogic::DispatchStrategy::RoundRobin;
            break;
        case 2:
            selectedStrategy = LiftLogic::DispatchStrategy::DistanceOnly;
            break;
        case 3:
            selectedStrategy = LiftLogic::DispatchStrategy::LiftLogicHeuristic;
            break;
        default:
            std::cout << "\nInvalid strategy choice. Keeping current strategy.\n\n";
            return;
    }

    std::cout << "\nSelected strategy: " << strategyLabel(selectedStrategy) << "\n\n";
}

// Menu option 5: run ONE strategy and show the result.
//
// Two-phase pipeline:
//   1) dispatch  -> decides which elevator takes each request and builds queues
//   2) simulation-> replays those queues on a clock and fills pickup/wait times
//
// Everything runs on COPIES. The stored requests and the base elevators are
// never modified, so later runs and comparisons still start from clean data.
void runSelectedSimulation(const LiftLogic::PassengerRequest requests[], int requestCount,
                           LiftLogic::Elevator elevators[], int elevatorCount,
                           LiftLogic::DispatchStrategy selectedStrategy) {
    if (requestCount <= 0) {
        std::cout << "\nNo requests stored. Use option 2 first.\n\n";
        return;
    }

    // PR 5 works on copies: stored manual requests and base elevators are not modified.
    LiftLogic::PassengerRequest workingRequests[LiftLogic::MAX_REQUESTS];
    for (int i = 0; i < requestCount; ++i) {
        workingRequests[i] = requests[i];
        workingRequests[i].assignedElevatorId = -1;
        workingRequests[i].pickupTime = -1;
        workingRequests[i].waitingTime = -1;
    }

    LiftLogic::Elevator workingElevators[LiftLogic::MAX_ELEVATOR_COUNT];
    resetElevators(workingElevators, elevatorCount);

    LiftLogic::assignRequests(workingRequests, requestCount, workingElevators, elevatorCount,
                              selectedStrategy);
    LiftLogic::runSimulation(workingRequests, requestCount, workingElevators, elevatorCount);

    std::cout << "\nSimulation strategy: " << strategyLabel(selectedStrategy) << "\n";
    LiftLogic::printElevatorStatus(workingElevators, elevatorCount);
    LiftLogic::printShaftSnapshot(workingElevators, elevatorCount, workingRequests, requestCount, 0);

    int finalTime = 0;
    for (int i = 0; i < elevatorCount; ++i) {
        if (workingElevators[i].freeAtTime > finalTime) {
            finalTime = workingElevators[i].freeAtTime;
        }
    }
    LiftLogic::printShaftSnapshot(workingElevators, elevatorCount, workingRequests, requestCount,
                                  finalTime);

    (void)elevators; // Base elevators are preserved for future runs.
}

// Menu option 6: fair comparison. runAllStrategies() gives every strategy the
// same stored requests and a fresh set of elevators, so the only difference is
// the dispatch rule itself.
void runComparison(const LiftLogic::PassengerRequest requests[], int requestCount, int elevatorCount,
                   LiftLogic::SimulationResult results[3]) {
    if (requestCount <= 0) {
        std::cout << "\nNo requests stored. Use option 2 first.\n\n";
        return;
    }

    LiftLogic::runAllStrategies(requests, requestCount, elevatorCount, results);
    std::cout << "\nStrategy comparison (same request set, " << elevatorCount << " elevators):\n";
    LiftLogic::printComparisonTable(results, 3);
    std::cout << "\nLiftLogic is a heuristic, not a guaranteed optimal strategy.\n\n";
}

void generateRequestsMenu(LiftLogic::PassengerRequest requests[], int& requestCount,
                          std::string& seedInfo) {
    const int remaining = LiftLogic::MAX_REQUESTS - requestCount;
    if (remaining <= 0) {
        std::cout << "\nRequest limit reached (" << LiftLogic::MAX_REQUESTS
                  << " requests).\n\n";
        return;
    }

    LiftLogic::printTrafficPatternMenu();
    int patternChoice = 0;
    if (!readIntInRange("Choice (1-3): ", 1, 3, patternChoice)) {
        return;
    }

    int count = 0;
    if (!readIntInRange("How many requests? (1-" + std::to_string(remaining) + "): ",
                        1, remaining, count)) {
        return;
    }

    int seed = 0;
    if (!readIntInRange("Seed (integer): ", std::numeric_limits<int>::min(),
                        std::numeric_limits<int>::max(), seed)) {
        return;
    }

    LiftLogic::TrafficPattern pattern = LiftLogic::TrafficPattern::Random;
    switch (patternChoice) {
        case 2:
            pattern = LiftLogic::TrafficPattern::MorningPeak;
            break;
        case 3:
            pattern = LiftLogic::TrafficPattern::ClassChangeover;
            break;
        default:
            break;
    }

    const int countBefore = requestCount;
    LiftLogic::generateRequests(requests, requestCount, count, seed, pattern);
    const int generated = requestCount - countBefore;

    seedInfo = "seed=" + std::to_string(seed) + ", " + patternLabel(pattern)
             + ", " + std::to_string(generated) + " request(s)";

    std::cout << "\nGenerated " << generated << " seeded request(s). Same pattern, "
              << "count, and seed always replay this table.\n";
    LiftLogic::printRequests(requests, requestCount);
}

// Menu option 8: save a report. Two computations happen here:
//   1) runAllStrategies() refreshes the comparison rows
//   2) a separate copy is dispatched+simulated with the SELECTED strategy so
//      the per-request table can show "Assigned" and "Wait" for that strategy
// The stored requests are still untouched.
void saveReportMenu(const LiftLogic::PassengerRequest requests[], int requestCount,
                    int elevatorCount, LiftLogic::SimulationResult results[3],
                    LiftLogic::DispatchStrategy selectedStrategy,
                    const std::string& seedInfo) {
    if (requestCount <= 0) {
        std::cout << "\nNo requests stored. Use option 2 or 3 first.\n\n";
        return;
    }

    // Recompute on save so the report always matches the current request set,
    // elevator count, and selected session data.
    LiftLogic::runAllStrategies(requests, requestCount, elevatorCount, results);

    // The stored requests keep their unassigned state for fairness. Build a
    // private working copy for the request table so it shows the assignment and
    // wait for the currently selected strategy.
    LiftLogic::PassengerRequest reportRequests[LiftLogic::MAX_REQUESTS];
    for (int i = 0; i < requestCount; ++i) {
        reportRequests[i] = requests[i];
        reportRequests[i].assignedElevatorId = -1;
        reportRequests[i].pickupTime = -1;
        reportRequests[i].waitingTime = -1;
    }

    LiftLogic::Elevator reportElevators[LiftLogic::MAX_ELEVATOR_COUNT];
    resetElevators(reportElevators, elevatorCount);
    LiftLogic::assignRequests(reportRequests, requestCount, reportElevators,
                              elevatorCount, selectedStrategy);
    LiftLogic::runSimulation(reportRequests, requestCount, reportElevators,
                             elevatorCount);

    const std::string filename = promptForFilename(
        "\nReport filename [reports/liftlogic_report.txt]: ",
        "reports/liftlogic_report.txt");

    if (LiftLogic::saveReport(filename, results, 3, reportRequests, requestCount,
                              elevatorCount, seedInfo)) {
        std::cout << "\nReport saved to " << filename << ".\n";
        std::cout << "It includes the comparison table and all " << requestCount
                  << " request row(s) for the selected strategy ("
                  << strategyLabel(selectedStrategy) << ").\n\n";
    } else {
        std::cout << "\nCould not save the report to " << filename << ".\n";
        std::cout << "Check that the folder exists and the path is writable.\n\n";
    }
}

void loadReportMenu() {
    const std::string filename = promptForFilename(
        "\nReport filename [reports/liftlogic_report.txt]: ",
        "reports/liftlogic_report.txt");

    std::cout << "\n";
    if (LiftLogic::loadReport(filename)) {
        std::cout << "\nReport loaded from " << filename << ".\n\n";
    } else {
        std::cout << "\nReport not loaded. Check the filename and try again.\n\n";
    }
}

// Menu option 7: what-if. The request set and strategy stay fixed; only the
// fleet size changes (1, 2, 3). runWhatIf() reuses runStrategy() three times.
//
// Side effect: the number typed here becomes the current elevator count for
// options 5 and 6 (the menu prints a reminder after the table).
void runWhatIfMenu(const LiftLogic::PassengerRequest requests[], int requestCount,
                   int& elevatorCount, LiftLogic::DispatchStrategy strategy) {
    if (requestCount <= 0) {
        std::cout << "\nNo requests stored. Use option 2 or 3 first.\n\n";
        return;
    }

    // The selected count becomes the session count for options 5 and 6; the
    // what-if table always compares 1, 2, and 3 elevators on the same input.
    if (!readIntInRange("\nSet current elevator count (1-3): ", 1, 3, elevatorCount)) {
        return;
    }

    LiftLogic::SimulationResult results[3];
    LiftLogic::runWhatIf(requests, requestCount, strategy, results);

    std::cout << "\nWhat-if: " << strategyLabel(strategy) << " on the same "
              << requestCount << " requests (1, 2, and 3 elevators):\n";
    LiftLogic::printWhatIfTable(results, 3);
    std::cout << "Stored requests were not modified. Current elevator count is now "
              << elevatorCount << ".\n\n";
}

} // namespace

int main() {
    // Session state. This is the "source of truth" for the whole program.
    // requests lives on the heap because MAX_REQUESTS structs are large for the
    // stack; elevators/results are small fixed arrays and stay on the stack.
    // main owns them and passes them (or copies) to the modules below.
    LiftLogic::PassengerRequest* requests = new LiftLogic::PassengerRequest[LiftLogic::MAX_REQUESTS];
    LiftLogic::Elevator elevators[LiftLogic::MAX_ELEVATOR_COUNT];
    LiftLogic::SimulationResult results[3];
    int requestCount = 0;
    int elevatorCount = LiftLogic::DEFAULT_ELEVATOR_COUNT;
    LiftLogic::DispatchStrategy selectedStrategy = LiftLogic::DispatchStrategy::LiftLogicHeuristic;
    std::string seedInfo = "manual";

    resetSession(requests, requestCount, elevators, elevatorCount, results);

    // Menu loop: read one whole line, validate it, then call the handler for
    // that option. EOF (or option 0) ends the session and frees the heap array.
    bool running = true;
    while (running) {
        printHeader();
        printMenu();

        int choice = -1;
        const LiftLogic::IntReadStatus status =
            LiftLogic::readIntegerLine(std::cin, choice);
        if (status == LiftLogic::IntReadStatus::Eof) {
            std::cin.clear();
            std::cout << "\nInput closed. Exiting LiftLogic.\n";
            break;
        }
        if (status == LiftLogic::IntReadStatus::Invalid) {
            std::cout << "\nInvalid input. Please enter a menu number.\n\n";
            continue;
        }

        switch (choice) {
            // Option 1 clears the session data (array reused, count back to 0);
            // all other cases delegate to the module that owns that feature.
            case 1:
                resetSession(requests, requestCount, elevators, elevatorCount, results);
                seedInfo = "manual";
                break;
            case 2:
                LiftLogic::enterRequests(requests, requestCount);
                break;
            case 3:
                generateRequestsMenu(requests, requestCount, seedInfo);
                break;
            case 4:
                selectStrategy(selectedStrategy);
                break;
            case 5:
                runSelectedSimulation(requests, requestCount, elevators, elevatorCount, selectedStrategy);
                break;
            case 6:
                runComparison(requests, requestCount, elevatorCount, results);
                break;
            case 7:
                runWhatIfMenu(requests, requestCount, elevatorCount, selectedStrategy);
                break;
            case 8:
                saveReportMenu(requests, requestCount, elevatorCount, results,
                               selectedStrategy, seedInfo);
                break;
            case 9:
                loadReportMenu();
                break;
            case 0:
                running = false;
                std::cout << "Exiting LiftLogic. Goodbye.\n";
                break;
            default:
                std::cout << "\nPlease choose a valid option (0-9).\n\n";
                break;
        }
    }

    delete[] requests;
    requests = nullptr;
    return 0;
}
