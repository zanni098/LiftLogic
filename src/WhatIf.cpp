// ==== VIVA NOTES ====
// File:   src/WhatIf.cpp
// What:   Compares 1, 2, and 3 elevators on the same requests.
// C++:    loops, reusing runStrategy, SimulationResult arrays.
// Links:  Reuses Comparison::runStrategy; called from main.
// ==== END VIVA NOTES ====

#include "WhatIf.h"

#include <iomanip>
#include <iostream>
#include <string>

#include "Constants.h"

namespace LiftLogic {

void runWhatIf(const PassengerRequest originalRequests[], int requestCount,
               DispatchStrategy strategy, SimulationResult results[3]) {
    if (results == nullptr) {
        return;
    }

    // results[0..2] hold the runs for 1, 2 and 3 elevators. Only the fleet size
    // changes; the requests and the selected strategy are identical every time.
    for (int elevatorCount = 1; elevatorCount <= MAX_ELEVATOR_COUNT; ++elevatorCount) {
        results[elevatorCount - 1] =
            runStrategy(std::to_string(elevatorCount), strategy, originalRequests,
                        requestCount, elevatorCount);
    }
}

void printWhatIfTable(const SimulationResult results[], int count) {
    std::ios savedState(nullptr);
    savedState.copyfmt(std::cout);

    std::cout << "\n" << std::left << std::setw(9) << "Elevators"
              << " | " << std::right << std::setw(8) << "Avg Wait"
              << " | " << std::setw(8) << "Max Wait"
              << " | " << std::setw(8) << "Movement"
              << " | " << std::setw(6) << "Served" << "\n";
    std::cout << "-----------+----------+----------+----------+-------\n";

    if (results == nullptr || count <= 0) {
        std::cout << "(no results to display)\n\n";
        std::cout.copyfmt(savedState);
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    for (int i = 0; i < count; ++i) {
        const SimulationResult& result = results[i];
        std::cout << std::left << std::setw(9) << result.strategyName
                  << " | " << std::right << std::setw(8) << result.averageWait
                  << " | " << std::setw(8) << result.maxWait
                  << " | " << std::setw(8) << result.totalMovement
                  << " | " << std::setw(6) << result.passengersServed << "\n";
    }
    std::cout << "\n";

    std::cout.copyfmt(savedState);
}

} // namespace LiftLogic
