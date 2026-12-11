// ==== VIVA NOTES ====
// File:   src/Comparison.cpp
// What:   Runs all three strategies on identical copies of the requests.
// C++:    copy semantics, fresh arrays per run, enum class dispatch.
// Links:  Uses Dispatch, Simulation, and Metrics; the result rows feed main,
//         WhatIf, and Report.
// ==== END VIVA NOTES ====

#include "Comparison.h"

#include "Constants.h"
#include "Dispatch.h"
#include "Metrics.h"
#include "Simulation.h"

namespace {

int boundedRequestCount(int requestCount) {
    if (requestCount <= 0) {
        return 0;
    }
    return (requestCount < LiftLogic::MAX_REQUESTS)
               ? requestCount
               : LiftLogic::MAX_REQUESTS;
}

void resetElevator(LiftLogic::Elevator& elevator, int id) {
    elevator.id = id;
    elevator.lastPlannedFloor = 0; // Ground for every strategy.
    elevator.freeAtTime = 0;
    elevator.queueSize = 0;
    elevator.totalMovement = 0;
    elevator.passengersServed = 0;
    for (int i = 0; i < LiftLogic::MAX_REQUESTS; ++i) {
        elevator.queueRequestIndices[i] = 0;
    }
}

} // namespace

namespace LiftLogic {

SimulationResult runStrategy(const std::string& strategyName,
                             DispatchStrategy strategy,
                             const PassengerRequest originalRequests[],
                             int requestCount,
                             int elevatorCount) {
    if (originalRequests == nullptr || requestCount <= 0
        || elevatorCount <= 0 || elevatorCount > MAX_ELEVATOR_COUNT) {
        return computeResult(strategyName, nullptr, 0, 0, 0);
    }

    const int count = boundedRequestCount(requestCount);

    // PR 4 writes assignments into the request array, and PR 5 fills pickup
    // and wait fields. Work on a copy so every strategy sees the same original
    // input and the stored request list is never mutated.
    PassengerRequest working[MAX_REQUESTS];
    for (int i = 0; i < count; ++i) {
        working[i] = originalRequests[i];
        working[i].assignedElevatorId = -1;
        working[i].pickupTime = -1;
        working[i].waitingTime = -1;
    }

    // Fresh elevators reset queues, clock, floor, and counters between runs.
    Elevator elevators[MAX_ELEVATOR_COUNT];
    for (int i = 0; i < elevatorCount; ++i) {
        resetElevator(elevators[i], i + 1);
    }

    assignRequests(working, count, elevators, elevatorCount, strategy);
    runSimulation(working, count, elevators, elevatorCount);

    int totalMovement = 0;
    int passengersServed = 0;
    for (int i = 0; i < elevatorCount; ++i) {
        totalMovement += elevators[i].totalMovement;
        passengersServed += elevators[i].passengersServed;
    }

    return computeResult(strategyName, working, count, totalMovement,
                         passengersServed);
}

// Fixed output contract: results[0]=Round-robin, results[1]=Distance-only,
// results[2]=LiftLogic. Every caller (menu, what-if, report) relies on this
// order. Each row is produced by runStrategy(), which starts from a clean copy.
void runAllStrategies(const PassengerRequest originalRequests[],
                      int requestCount,
                      int elevatorCount,
                      SimulationResult results[3]) {
    if (results == nullptr) {
        return;
    }

    const std::string names[3] = {"Round-robin", "Distance-only",
                                  "LiftLogic heuristic"};
    const DispatchStrategy strategies[3] = {
        DispatchStrategy::RoundRobin,
        DispatchStrategy::DistanceOnly,
        DispatchStrategy::LiftLogicHeuristic};

    for (int i = 0; i < 3; ++i) {
        results[i] = runStrategy(names[i], strategies[i], originalRequests,
                                 requestCount, elevatorCount);
    }
}

} // namespace LiftLogic
