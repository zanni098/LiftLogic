// Manual smoke test for issue #23: dispatch must follow arrival order.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/OrderIndependenceTest.cpp -o order_independence_test
#include <iostream>
#include <sstream>
#include <string>

#include "Comparison.h"
#include "PassengerRequest.h"
#include "RequestOrder.h"
#include "SimulationResult.h"

namespace {

using namespace LiftLogic;

bool check(bool condition, const std::string& label) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << label << "\n";
    return condition;
}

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

bool sameResult(const SimulationResult& left, const SimulationResult& right) {
    return left.strategyName == right.strategyName
        && left.averageWait == right.averageWait
        && left.maxWait == right.maxWait
        && left.totalMovement == right.totalMovement
        && left.passengersServed == right.passengersServed;
}

std::string captureTable(const SimulationResult results[], int count) {
    std::ostringstream captured;
    std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());
    printComparisonTable(results, count);
    std::cout.rdbuf(previous);
    return captured.str();
}

} // namespace

int main() {
    const int count = 6;

    // The same six requests, deliberately entered in two different orders.
    PassengerRequest orderA[count] = {
        makeRequest(1, 0, 3, 0),
        makeRequest(2, 2, -1, 2),
        makeRequest(3, -1, 5, 1),
        makeRequest(6, 0, -1, 1),
        makeRequest(4, 4, 0, 3),
        makeRequest(5, 1, 5, 5)};

    PassengerRequest orderB[count] = {
        makeRequest(5, 1, 5, 5),
        makeRequest(6, 0, -1, 1),
        makeRequest(4, 4, 0, 3),
        makeRequest(1, 0, 3, 0),
        makeRequest(2, 2, -1, 2),
        makeRequest(3, -1, 5, 1)};

    PassengerRequest snapshotA[count];
    PassengerRequest snapshotB[count];
    for (int i = 0; i < count; ++i) {
        snapshotA[i] = orderA[i];
        snapshotB[i] = orderB[i];
    }

    SimulationResult resultsA[3];
    SimulationResult resultsB[3];
    runAllStrategies(orderA, count, 2, resultsA);
    runAllStrategies(orderB, count, 2, resultsB);

    bool ok = true;

    int order[count];
    sortRequestIndicesByArrival(orderA, count, order);
    ok = check(orderA[order[0]].id == 1
               && orderA[order[1]].id == 3
               && orderA[order[2]].id == 6
               && orderA[order[3]].id == 2
               && orderA[order[4]].id == 4
               && orderA[order[5]].id == 5,
               "same-arrival requests tie-break by id") && ok;

    bool unchanged = true;
    for (int i = 0; i < count; ++i) {
        unchanged = unchanged && sameRequest(orderA[i], snapshotA[i])
                             && sameRequest(orderB[i], snapshotB[i]);
    }
    ok = check(unchanged, "stored requests remain unchanged in both entry orders") && ok;

    bool allServed = true;
    bool metricsMatch = true;
    for (int i = 0; i < 3; ++i) {
        allServed = allServed && resultsA[i].passengersServed == count
                              && resultsB[i].passengersServed == count;
        metricsMatch = metricsMatch && sameResult(resultsA[i], resultsB[i]);
    }
    ok = check(allServed, "all six requests are served by every strategy") && ok;
    ok = check(metricsMatch, "comparison metrics match for both entry orders") && ok;

    const std::string tableA = captureTable(resultsA, 3);
    const std::string tableB = captureTable(resultsB, 3);
    ok = check(!tableA.empty() && tableA == tableB,
               "captured comparison tables are identical") && ok;

    std::cout << "\nComparison table for both entry orders:\n" << tableA;
    std::cout << (ok ? "PASS: arrival-order dispatch is independent of entry order.\n"
                     : "FAIL: arrival-order dispatch check failed.\n");
    return ok ? 0 : 1;
}
