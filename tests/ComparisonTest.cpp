// Manual smoke test for PR 6 comparison helpers.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/ComparisonTest.cpp -o comparison_test
#include <iostream>
#include <sstream>
#include <string>

#include "Comparison.h"
#include "Metrics.h"
#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace {

using namespace LiftLogic;

PassengerRequest makeRequest(int id, int pickup, int destination, int arrival) {
    PassengerRequest request;
    request.id = id;
    request.pickupFloor = pickup;
    request.destinationFloor = destination;
    request.arrivalTime = arrival;
    request.assignedElevatorId = -1;
    request.pickupTime = -1;
    request.waitingTime = -1;
    return request;
}

bool sameRequest(const PassengerRequest& left, const PassengerRequest& right) {
    return left.id == right.id
        && left.pickupFloor == right.pickupFloor
        && left.destinationFloor == right.destinationFloor
        && left.arrivalTime == right.arrivalTime
        && left.assignedElevatorId == right.assignedElevatorId
        && left.pickupTime == right.pickupTime
        && left.waitingTime == right.waitingTime;
}

std::string captureTable(const SimulationResult results[], int count) {
    std::ostringstream captured;
    std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());
    printComparisonTable(results, count);
    std::cout.rdbuf(previous);
    return captured.str();
}

int countTableRows(const std::string& table) {
    const std::string expectedNames[3] = {"Round-robin", "Distance-only",
                                          "LiftLogic heuristic"};
    std::istringstream lines(table);
    std::string line;
    int rows = 0;
    while (std::getline(lines, line)) {
        for (const std::string& name : expectedNames) {
            if (line.compare(0, name.size(), name) == 0) {
                ++rows;
                break;
            }
        }
    }
    return rows;
}

} // namespace

int main() {
    // Five fixed requests, deliberately not sorted by arrival time.
    PassengerRequest originalRequests[5] = {
        makeRequest(1, 0, 3, 0),
        makeRequest(2, 2, -1, 2),
        makeRequest(3, -1, 5, 1),
        makeRequest(4, 4, 0, 3),
        makeRequest(5, 1, 5, 5)};

    PassengerRequest snapshot[5];
    for (int i = 0; i < 5; ++i) {
        snapshot[i] = originalRequests[i];
    }

    SimulationResult results[3];
    runAllStrategies(originalRequests, 5, 2, results);

    bool ok = true;
    const int served = results[0].passengersServed;
    ok = ok && served == 5
            && results[1].passengersServed == served
            && results[2].passengersServed == served;

    for (int i = 0; i < 5; ++i) {
        ok = ok && sameRequest(originalRequests[i], snapshot[i]);
    }

    const std::string table = captureTable(results, 3);
    ok = ok && countTableRows(table) == 3;

    // The name intentionally says "heuristic"; this module makes no claim of
    // mathematical optimality.
    ok = ok && results[2].strategyName == "LiftLogic heuristic"
            && results[2].strategyName.find("optimal") == std::string::npos;

    std::cout << table;
    std::cout << (ok ? "PASS: comparison helpers produced a fair three-row table.\n"
                     : "FAIL: comparison helper check failed.\n");
    return ok ? 0 : 1;
}
