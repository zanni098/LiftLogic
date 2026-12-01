#include <iostream>
#include <limits>
#include <string>

#include "Comparison.h"
#include "Constants.h"
#include "Dispatch.h"
#include "Elevator.h"
#include "FloorUtils.h"
#include "Metrics.h"
#include "PassengerRequest.h"
#include "RequestInput.h"
#include "Simulation.h"
#include "SimulationResult.h"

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

void printNotImplemented(const std::string& feature) {
    std::cout << "\n[Not implemented yet] " << feature
              << " is planned in upcoming PRs.\n\n";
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
    if (!(std::cin >> choice)) {
        if (std::cin.eof()) {
            std::cin.clear();
            std::cout << "\nInput closed. Keeping current strategy.\n\n";
            return;
        }
        std::cin.clear();
        std::string badInput;
        std::getline(std::cin, badInput);
        std::cout << "\nInvalid input. Keeping current strategy.\n\n";
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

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

} // namespace

int main() {
    LiftLogic::PassengerRequest* requests = new LiftLogic::PassengerRequest[LiftLogic::MAX_REQUESTS];
    LiftLogic::Elevator elevators[LiftLogic::MAX_ELEVATOR_COUNT];
    LiftLogic::SimulationResult results[3];
    int requestCount = 0;
    int elevatorCount = LiftLogic::DEFAULT_ELEVATOR_COUNT;
    LiftLogic::DispatchStrategy selectedStrategy = LiftLogic::DispatchStrategy::LiftLogicHeuristic;

    resetSession(requests, requestCount, elevators, elevatorCount, results);

    bool running = true;
    while (running) {
        printHeader();
        printMenu();

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                std::cout << "\nInput closed. Exiting LiftLogic.\n";
                break;
            }
            std::cin.clear();
            std::string badInput;
            std::getline(std::cin, badInput);
            std::cout << "\nInvalid input. Please enter a menu number.\n\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                resetSession(requests, requestCount, elevators, elevatorCount, results);
                break;
            case 2:
                LiftLogic::enterRequests(requests, requestCount);
                break;
            case 3:
                printNotImplemented("Random request generation");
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
                printNotImplemented("What-if elevator count mode");
                break;
            case 8:
                printNotImplemented("Save report");
                break;
            case 9:
                printNotImplemented("Load previous report");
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
