// Manual smoke test for PR 5 simulation helpers.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp src/Simulation.cpp tests/SimulationTest.cpp -o simulation_test
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "Constants.h"
#include "Dispatch.h"
#include "Elevator.h"
#include "FloorUtils.h"
#include "PassengerRequest.h"
#include "Simulation.h"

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
    return request;
}

void resetElevators(Elevator elevators[], int count) {
    for (int i = 0; i < count; ++i) {
        elevators[i] = Elevator();
        elevators[i].id = i + 1;
    }
}

} // namespace

int main() {
    bool ok = true;

    // 1. Insertion sort: arrival time first, id for ties.
    PassengerRequest sorting[MAX_REQUESTS];
    sorting[0] = makeRequest(1, 0, 3, 5);
    sorting[1] = makeRequest(2, 2, -1, 1);
    sorting[2] = makeRequest(3, -1, 5, 3);
    sorting[3] = makeRequest(4, 1, 4, 1);

    sortRequestsByArrival(sorting, 4);
    ok = check(sorting[0].id == 2 && sorting[1].id == 4
               && sorting[2].id == 3 && sorting[3].id == 1,
               "sortRequestsByArrival orders by arrival then id") && ok;
    ok = check(sorting[0].arrivalTime == 1 && sorting[1].arrivalTime == 1
               && sorting[2].arrivalTime == 3 && sorting[3].arrivalTime == 5,
               "sorted arrival times are non-decreasing") && ok;

    // 2. End-to-end run: original stored requests must never be modified.
    PassengerRequest stored[MAX_REQUESTS];
    stored[0] = makeRequest(1, 0, 3, 0);  // Ground -> 3, arrives at t=0.
    stored[1] = makeRequest(2, 2, -1, 2); // Floor 2 -> B, arrives at t=2.
    stored[2] = makeRequest(3, -1, 5, 1); // B -> 5, arrives at t=1.

    PassengerRequest working[MAX_REQUESTS];
    for (int i = 0; i < 3; ++i) {
        working[i] = stored[i];
    }

    Elevator elevators[MAX_ELEVATOR_COUNT];
    resetElevators(elevators, 2);
    assignRequests(working, 3, elevators, 2, DispatchStrategy::RoundRobin);
    runSimulation(working, 3, elevators, 2);

    // E1 starts at Ground/t=0: P1 pickup 0 (wait 0), then P3 pickup 7 (wait 6).
    // E2 starts at Ground/t=0: P2 pickup 4 (wait 2).
    ok = check(working[0].pickupTime == 0 && working[0].waitingTime == 0,
               "P1: Ground->3 at t=0 is picked up at t=0 (wait 0)") && ok;
    ok = check(working[1].pickupTime == 4 && working[1].waitingTime == 2,
               "P2: floor 2->B at t=2 is picked up at t=4 (wait 2)") && ok;
    ok = check(working[2].pickupTime == 7 && working[2].waitingTime == 6,
               "P3: B->5 at t=1 is picked up at t=7 (wait 6)") && ok;
    ok = check(working[0].waitingTime >= 0 && working[1].waitingTime >= 0
               && working[2].waitingTime >= 0,
               "all waiting times are non-negative") && ok;
    ok = check(elevators[0].totalMovement == 13
               && elevators[0].passengersServed == 2
               && elevators[0].freeAtTime == 13
               && elevators[0].lastPlannedFloor == 5,
               "E1 movement/served/clock/floor update correctly") && ok;
    ok = check(elevators[1].totalMovement == 5
               && elevators[1].passengersServed == 1
               && elevators[1].freeAtTime == 7
               && elevators[1].lastPlannedFloor == -1,
               "E2 movement/served/clock/floor update correctly") && ok;
    ok = check(stored[0].assignedElevatorId == -1
               && stored[0].pickupTime == -1
               && stored[0].waitingTime == -1
               && stored[0].id == 1 && stored[1].id == 2 && stored[2].id == 3,
               "original stored requests are unchanged") && ok;

    // 3. Empty queues and zero requests must not crash or leave stale state.
    Elevator idle[MAX_ELEVATOR_COUNT];
    resetElevators(idle, 2);
    idle[0].queueSize = 4;
    idle[0].freeAtTime = 99;
    idle[0].lastPlannedFloor = 4;
    idle[0].totalMovement = 42;
    idle[0].passengersServed = 7;
    runSimulation(nullptr, 0, idle, 2);
    ok = check(idle[0].queueSize == 0 && idle[0].freeAtTime == 0
               && idle[0].lastPlannedFloor == 0
               && idle[0].totalMovement == 0
               && idle[0].passengersServed == 0
               && idle[1].freeAtTime == 0,
               "zero requests reset elevator state safely") && ok;

    // 4. Shaft/status view: all 7 floors top-down and readable wait labels.
    std::ostringstream captured;
    std::streambuf* originalBuffer = std::cout.rdbuf(captured.rdbuf());
    printElevatorStatus(idle, 2);
    printShaftSnapshot(idle, 2, stored, 3, 2);
    std::cout.rdbuf(originalBuffer);

    const std::string output = captured.str();
    const std::string floors[] = {" 5 |", " 4 |", " 3 |", " 2 |",
                                  " 1 |", " G |", " B |"};
    bool allFloors = true;
    for (const std::string& floor : floors) {
        allFloors = allFloors && output.find(floor) != std::string::npos;
    }
    ok = check(allFloors, "shaft snapshot prints all 7 floors top-down") && ok;
    ok = check(output.find("P1 -> 3") != std::string::npos
               && output.find("P2 -> B") != std::string::npos
               && output.find("P3 -> 5") != std::string::npos,
               "shaft snapshot lists waiting passengers at t=2") && ok;

    // 5. Snapshot positions are reconstructed at the requested time.
    std::ostringstream startView;
    std::ostringstream finalView;
    originalBuffer = std::cout.rdbuf(startView.rdbuf());
    printShaftSnapshot(elevators, 2, working, 3, 0);
    std::cout.rdbuf(originalBuffer);
    originalBuffer = std::cout.rdbuf(finalView.rdbuf());
    printShaftSnapshot(elevators, 2, working, 3, 13);
    std::cout.rdbuf(originalBuffer);

    const std::string startOutput = startView.str();
    const std::string finalOutput = finalView.str();
    ok = check(startOutput.find(" G |E1  |E2  |") != std::string::npos,
               "shaft snapshot at t=0 starts both elevators at Ground") && ok;
    ok = check(finalOutput.find(" 5 |E1  |    |") != std::string::npos
               && finalOutput.find(" B |    |E2  |") != std::string::npos,
               "shaft snapshot at final time shows final elevator floors") && ok;

    // 6. The largest accepted arrival time stays inside int range.
    PassengerRequest large[MAX_REQUESTS];
    large[0] = makeRequest(1, 0, 5, MAX_ARRIVAL_TIME);
    large[0].assignedElevatorId = 1;
    Elevator largeElevators[MAX_ELEVATOR_COUNT];
    resetElevators(largeElevators, 1);
    largeElevators[0].queueRequestIndices[0] = 0;
    largeElevators[0].queueSize = 1;
    runSimulation(large, 1, largeElevators, 1);
    ok = check(large[0].waitingTime == 0
               && large[0].pickupTime == MAX_ARRIVAL_TIME
               && largeElevators[0].freeAtTime == MAX_ARRIVAL_TIME + 5,
               "maximum accepted arrival is simulated without overflow") && ok;

    // 7. A request beyond the accepted range is skipped, not overflowed.
    PassengerRequest beyond[MAX_REQUESTS];
    beyond[0] = makeRequest(1, 0, 5, std::numeric_limits<int>::max());
    beyond[0].assignedElevatorId = 1;
    Elevator beyondElevators[MAX_ELEVATOR_COUNT];
    resetElevators(beyondElevators, 1);
    beyondElevators[0].queueRequestIndices[0] = 0;
    beyondElevators[0].queueSize = 1;
    runSimulation(beyond, 1, beyondElevators, 1);
    ok = check(beyond[0].waitingTime == -1
               && beyondElevators[0].passengersServed == 0,
               "out-of-range arrival is skipped without overflow") && ok;

    std::cout << (ok ? "ALL SIMULATION TESTS PASSED\n" : "SIMULATION TEST FAILURES\n");
    return ok ? 0 : 1;
}
