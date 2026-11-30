#include "Metrics.h"

#include <iomanip>
#include <iostream>
#include <string>

namespace LiftLogic {

SimulationResult computeResult(const std::string& strategyName,
                               const PassengerRequest requests[],
                               int requestCount,
                               int totalMovement,
                               int passengersServed) {
    SimulationResult result;
    result.strategyName = strategyName;
    result.totalMovement = totalMovement;

    int waitSum = 0;
    int maxWait = 0;
    int served = 0;

    if (requests != nullptr) {
        for (int i = 0; i < requestCount; ++i) {
            const int wait = requests[i].waitingTime;
            if (wait < 0) {
                continue; // Unserved request: no wait to include.
            }
            ++served;
            waitSum += wait;
            if (wait > maxWait) {
                maxWait = wait;
            }
        }
    }

    // No per-request data: trust the count supplied by the caller.
    if (requestCount <= 0) {
        served = passengersServed;
    }

    result.passengersServed = served;
    result.maxWait = maxWait;
    // Guard the division so an empty/unserved request set stays defined.
    result.averageWait = (served > 0)
                             ? static_cast<double>(waitSum) / served
                             : 0.0;

    return result;
}

void printResult(const SimulationResult& result) {
    std::ios savedState(nullptr);
    savedState.copyfmt(std::cout);

    std::cout << "Strategy: " << result.strategyName << "\n";
    std::cout << "  Average wait:      " << std::fixed << std::setprecision(2)
              << result.averageWait << "\n";
    std::cout << "  Longest wait:      " << result.maxWait << "\n";
    std::cout << "  Total movement:    " << result.totalMovement << " floors\n";
    std::cout << "  Passengers served: " << result.passengersServed << "\n";

    std::cout.copyfmt(savedState);
}

void printComparisonTable(const SimulationResult results[], int count) {
    std::ios savedState(nullptr);
    savedState.copyfmt(std::cout);

    std::cout << "\n" << std::left << std::setw(20) << "Strategy"
              << " | " << std::right << std::setw(8) << "Avg Wait"
              << " | " << std::setw(8) << "Max Wait"
              << " | " << std::setw(8) << "Movement"
              << " | " << std::setw(6) << "Served" << "\n";
    std::cout << "---------------------+----------+----------+----------+-------\n";

    if (results == nullptr || count <= 0) {
        std::cout << "(no results to display)\n\n";
        std::cout.copyfmt(savedState);
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    for (int i = 0; i < count; ++i) {
        const SimulationResult& result = results[i];
        std::cout << std::left << std::setw(20) << result.strategyName
                  << " | " << std::right << std::setw(8) << result.averageWait
                  << " | " << std::setw(8) << result.maxWait
                  << " | " << std::setw(8) << result.totalMovement
                  << " | " << std::setw(6) << result.passengersServed << "\n";
    }
    std::cout << "\n";

    std::cout.copyfmt(savedState);
}

} // namespace LiftLogic
