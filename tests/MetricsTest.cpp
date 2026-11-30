// Manual smoke test for PR 3 metrics helpers.
// Build separately so it does not add a second main() to src/*.cpp:
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Metrics.cpp tests/MetricsTest.cpp -o metrics_test
#include <cmath>
#include <iostream>

#include "Metrics.h"
#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace {

bool nearlyEqual(double actual, double expected) {
    return std::fabs(actual - expected) < 0.0001;
}

} // namespace

int main() {
    using namespace LiftLogic;

    PassengerRequest requests[4];
    requests[0].waitingTime = 2;
    requests[1].waitingTime = 4;
    requests[2].waitingTime = 6;
    requests[3].waitingTime = -1; // Unserved: excluded from wait statistics.

    // Waits 2, 4, 6 -> average 4.00, max 6, served 3.
    SimulationResult mock = computeResult("Mock strategy", requests, 4, 12, 3);
    bool ok = nearlyEqual(mock.averageWait, 4.0)
           && mock.maxWait == 6
           && mock.totalMovement == 12
           && mock.passengersServed == 3;

    // Empty and zero-served cases must not divide by zero.
    SimulationResult empty = computeResult("No requests", requests, 0, 0, 0);
    ok = ok && nearlyEqual(empty.averageWait, 0.0)
            && empty.maxWait == 0
            && empty.passengersServed == 0;

    SimulationResult unserved = computeResult("All unserved", requests + 3, 1, 0, 0);
    ok = ok && nearlyEqual(unserved.averageWait, 0.0)
            && unserved.maxWait == 0
            && unserved.passengersServed == 0;

    printResult(mock);
    SimulationResult comparison[] = {mock, empty, unserved};
    printComparisonTable(comparison, 3);

    std::cout << (ok ? "PASS: metrics helpers produced expected values.\n"
                     : "FAIL: metrics helper check failed.\n");
    return ok ? 0 : 1;
}
