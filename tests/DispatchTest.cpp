// Manual smoke test for PR 4 dispatch helpers.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp tests/DispatchTest.cpp -o dispatch_test
#include <iostream>
#include <limits>
#include <string>

#include "Constants.h"
#include "Dispatch.h"
#include "Elevator.h"
#include "FloorUtils.h"
#include "PassengerRequest.h"

namespace {

using namespace LiftLogic;

bool check(bool condition, const std::string& label) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << label << "\n";
    return condition;
}

void resetElevators(Elevator elevators[], int count) {
    for (int i = 0; i < count; ++i) {
        elevators[i].id = i + 1;
        elevators[i].lastPlannedFloor = 0;
        elevators[i].freeAtTime = 0;
        elevators[i].queueSize = 0;
        elevators[i].totalMovement = 0;
        elevators[i].passengersServed = 0;
    }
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

void printAssignment(const PassengerRequest& request) {
    std::cout << "  Request " << request.id
              << " (" << floorLabel(request.pickupFloor) << " -> "
              << floorLabel(request.destinationFloor) << ", t=" << request.arrivalTime
              << ") -> Elevator " << request.assignedElevatorId << "\n";
}

} // namespace

int main() {
    Elevator elevators[MAX_ELEVATOR_COUNT];

    // Issue test case: E1 last G/free 2, E2 last 5/free 0, pickup 1 at t=0.
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    elevators[0].lastPlannedFloor = 0;
    elevators[0].freeAtTime = 2;
    elevators[1].lastPlannedFloor = 5;
    elevators[1].freeAtTime = 0;

    const int estimateE1 = estimatePickupTime(elevators[0], 1, 0);
    const int estimateE2 = estimatePickupTime(elevators[1], 1, 0);

    bool ok = true;
    ok = check(estimateE1 == 3, "estimate E1 = max(0,2) + |G-1| = 3") && ok;
    ok = check(estimateE2 == 4, "estimate E2 = max(0,0) + |5-1| = 4") && ok;

    // LiftLogic heuristic should pick E1 and update its planning state.
    PassengerRequest liftRequests[1] = {makeRequest(1, 1, 4, 0)};
    assignLiftLogic(liftRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT);
    ok = check(liftRequests[0].assignedElevatorId == 1, "LiftLogic assigns request to E1") && ok;
    ok = check(elevators[0].queueSize == 1
            && elevators[0].queueRequestIndices[0] == 0,
               "chosen elevator queues request index 0") && ok;
    ok = check(elevators[0].freeAtTime == 6,
               "freeAtTime = pickup 3 + |1-4| = 6") && ok;
    ok = check(elevators[0].lastPlannedFloor == 4,
               "lastPlannedFloor updates to destination 4") && ok;
    ok = check(elevators[0].totalMovement == 0,
               "movement counter left to simulation PR 5") && ok;

    // Distance-only should also pick E1 (distance 1 vs 4).
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    elevators[0].lastPlannedFloor = 0;
    elevators[1].lastPlannedFloor = 5;
    PassengerRequest distanceRequests[1] = {makeRequest(1, 1, 4, 0)};
    assignDistanceOnly(distanceRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT);
    ok = check(distanceRequests[0].assignedElevatorId == 1,
               "Distance-only assigns request to E1") && ok;

    // Round-robin with 4 requests and 2 elevators: E1, E2, E1, E2.
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    PassengerRequest roundRobinRequests[4] = {
        makeRequest(1, 0, 2, 0),
        makeRequest(2, 0, 3, 1),
        makeRequest(3, 0, 4, 2),
        makeRequest(4, 0, 5, 3)
    };
    assignRoundRobin(roundRobinRequests, 4, elevators, DEFAULT_ELEVATOR_COUNT);
    const int expectedRoundRobin[4] = {1, 2, 1, 2};
    bool roundRobinOk = true;
    for (int i = 0; i < 4; ++i) {
        roundRobinOk = roundRobinOk && roundRobinRequests[i].assignedElevatorId == expectedRoundRobin[i];
    }
    ok = check(roundRobinOk, "round-robin pattern = E1, E2, E1, E2") && ok;

    // Tie handling: equal distance and equal estimate choose the lower id.
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    elevators[0].lastPlannedFloor = -1; // distance to floor 1 = 2
    elevators[1].lastPlannedFloor = 3;  // distance to floor 1 = 2
    PassengerRequest tieRequests[1] = {makeRequest(1, 1, 4, 0)};
    assignDistanceOnly(tieRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT);
    ok = check(tieRequests[0].assignedElevatorId == 1,
               "distance tie chooses lower elevator id") && ok;

    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    elevators[0].lastPlannedFloor = 0; // estimate to floor 1 = 1
    elevators[1].lastPlannedFloor = 2; // estimate to floor 1 = 1
    PassengerRequest estimateTieRequests[1] = {makeRequest(1, 1, 4, 0)};
    assignLiftLogic(estimateTieRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT);
    ok = check(estimateTieRequests[0].assignedElevatorId == 1,
               "estimate tie chooses lower elevator id") && ok;

    // Invalid requests are skipped and remain unassigned.
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    PassengerRequest invalidRequests[1] = {makeRequest(1, 3, 3, 0)};
    assignRequests(invalidRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT,
                   DispatchStrategy::LiftLogicHeuristic);
    ok = check(invalidRequests[0].assignedElevatorId == -1
            && elevators[0].queueSize == 0,
               "invalid request is skipped") && ok;

    // Huge inputs saturate or are skipped instead of overflowing.
    resetElevators(elevators, DEFAULT_ELEVATOR_COUNT);
    const int huge = std::numeric_limits<int>::max();
    ok = check(estimatePickupTime(elevators[0], 5, huge) == huge,
               "estimatePickupTime saturates at INT_MAX") && ok;

    PassengerRequest hugeRequests[1] = {makeRequest(1, 0, 5, huge)};
    assignRequests(hugeRequests, 1, elevators, DEFAULT_ELEVATOR_COUNT,
                   DispatchStrategy::LiftLogicHeuristic);
    ok = check(hugeRequests[0].assignedElevatorId == -1,
               "arrival beyond MAX_ARRIVAL_TIME is not assigned") && ok;

    std::cout << "\nAssignments from round-robin test:\n";
    for (int i = 0; i < 4; ++i) {
        printAssignment(roundRobinRequests[i]);
    }

    std::cout << "\n" << (ok ? "PASS: dispatch helpers produced expected values.\n"
                             : "FAIL: dispatch helper check failed.\n");
    return ok ? 0 : 1;
}
