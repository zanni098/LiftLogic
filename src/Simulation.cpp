// ==== VIVA NOTES ====
// File:   src/Simulation.cpp
// What:   Executes dispatch queues, computes waits/movement, prints status
//         and shaft snapshots.
// C++:    index mapping, insertion sort, pointer/array loops,
//         const-correctness, std::max, long long arithmetic, iostream
//         formatting.
// Links:  Consumes Dispatch output and writes pickup/wait times back to the
//         working request array.
// ==== END VIVA NOTES ====

#include "Simulation.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>

#include "Constants.h"
#include "FloorUtils.h"
#include "RequestOrder.h"

namespace {

bool isSimulatableRequest(const LiftLogic::PassengerRequest& request) {
    return LiftLogic::isValidFloor(request.pickupFloor)
        && LiftLogic::isValidFloor(request.destinationFloor)
        && request.pickupFloor != request.destinationFloor
        && request.arrivalTime >= 0
        && request.arrivalTime <= LiftLogic::MAX_ARRIVAL_TIME;
}

int boundedCount(int requestCount) {
    if (requestCount <= 0) {
        return 0;
    }
    return (requestCount < LiftLogic::MAX_REQUESTS)
               ? requestCount
               : LiftLogic::MAX_REQUESTS;
}

void sortQueueByArrival(LiftLogic::Elevator& elevator,
                        const LiftLogic::PassengerRequest requests[]) {
    for (int i = 1; i < elevator.queueSize; ++i) {
        const int keyIndex = elevator.queueRequestIndices[i];
        int j = i - 1;
        while (j >= 0 && LiftLogic::comesBeforeArrival(
                              requests[keyIndex],
                              requests[elevator.queueRequestIndices[j]])) {
            elevator.queueRequestIndices[j + 1] = elevator.queueRequestIndices[j];
            --j;
        }
        elevator.queueRequestIndices[j + 1] = keyIndex;
    }
}

// Move one floor per time unit from `from` toward `to`, stopping after `steps`.
int advanceFloor(int from, int to, long long steps) {
    int floor = from;
    const int direction = (to > from) ? 1 : -1;
    long long remaining = steps;
    while (remaining > 0 && floor != to) {
        floor += direction;
        --remaining;
    }
    return floor;
}

// Reconstruct where an elevator is at `snapshotTime` by replaying its assigned
// requests in service order. The queue itself is stored in the caller's input
// order, so it is sorted locally here instead of relying on array order.
//
// This is a replay, not stored history: each call starts at Ground/time 0 and
// advances one floor per time unit until it reaches `snapshotTime`. That is why
// snapshots at t=0 and at the final time can both be produced from one run.
int elevatorFloorAtTime(const LiftLogic::Elevator& elevator,
                        const LiftLogic::PassengerRequest requests[],
                        int requestCount, int snapshotTime) {
    if (requests == nullptr || elevator.queueSize <= 0) {
        return 0; // Every elevator starts at Ground.
    }

    const int count = boundedCount(requestCount);
    int ordered[LiftLogic::MAX_REQUESTS];
    int orderedCount = 0;
    for (int q = 0; q < elevator.queueSize && q < LiftLogic::MAX_REQUESTS; ++q) {
        const int index = elevator.queueRequestIndices[q];
        if (index >= 0 && index < count
            && requests[index].assignedElevatorId == elevator.id
            && isSimulatableRequest(requests[index])) {
            ordered[orderedCount++] = index;
        }
    }

    for (int i = 1; i < orderedCount; ++i) {
        const int keyIndex = ordered[i];
        int j = i - 1;
        while (j >= 0 && LiftLogic::comesBeforeArrival(requests[keyIndex],
                                                       requests[ordered[j]])) {
            ordered[j + 1] = ordered[j];
            --j;
        }
        ordered[j + 1] = keyIndex;
    }

    int currentFloor = 0;
    long long freeAtTime = 0;
    const long long at = snapshotTime;

    for (int q = 0; q < orderedCount; ++q) {
        const LiftLogic::PassengerRequest& request = requests[ordered[q]];
        const long long departAt =
            std::max<long long>(request.arrivalTime, freeAtTime);

        if (at <= departAt) {
            return currentFloor;
        }

        const long long travelToPickup =
            LiftLogic::floorsDistance(currentFloor, request.pickupFloor);
        const long long pickupTime = departAt + travelToPickup;
        if (at < pickupTime) {
            return advanceFloor(currentFloor, request.pickupFloor, at - departAt);
        }

        const long long travelToDestination =
            LiftLogic::floorsDistance(request.pickupFloor, request.destinationFloor);
        const long long dropoffTime = pickupTime + travelToDestination;
        if (at < dropoffTime) {
            return advanceFloor(request.pickupFloor, request.destinationFloor,
                                at - pickupTime);
        }

        currentFloor = request.destinationFloor;
        freeAtTime = dropoffTime;
    }

    return currentFloor;
}

} // namespace

namespace LiftLogic {

void sortRequestsByArrival(PassengerRequest requests[], int requestCount) {
    if (requests == nullptr || requestCount <= 1) {
        return;
    }

    const int count = boundedCount(requestCount);
    int order[MAX_REQUESTS];
    sortRequestIndicesByArrival(requests, count, order);

    PassengerRequest sorted[MAX_REQUESTS];
    for (int i = 0; i < count; ++i) {
        sorted[i] = requests[order[i]];
    }
    for (int i = 0; i < count; ++i) {
        requests[i] = sorted[i];
    }
}

// Execute the queues produced by Dispatch.
//
// The key idea is index mapping. Requests are processed in ARRIVAL order (the
// rule shared with Dispatch), but results must be written back to the caller's
// ORIGINAL array positions. Three arrays bridge the two worlds:
//
//   sortedIndices[s]      = original index of the request processed s-th
//   sortedRequests[s]     = copy of that request (arrival-ordered workspace)
//   positionOfOriginal[o] = sorted position of original request o
//
// Example: original positions {0, 1, 2} have arrival times {t=5, t=1, t=3}.
// Arrival order is original 1, then 2, then 0, so:
//   sortedIndices      = {1, 2, 0}
//   positionOfOriginal = {2, 0, 1}
// A request keeps its own id; only its array position moves.
//
// For each elevator the queue is converted to sorted positions, replayed from
// Ground/time 0, then converted back to original indexes for display.
void runSimulation(PassengerRequest workingRequests[], int requestCount,
                   Elevator elevators[], int elevatorCount) {
    if (elevators == nullptr || elevatorCount <= 0
        || elevatorCount > MAX_ELEVATOR_COUNT) {
        return;
    }

    const int count = boundedCount(requestCount);

    if (count <= 0 || workingRequests == nullptr) {
        for (int e = 0; e < elevatorCount; ++e) {
            Elevator* elevator = elevators + e;
            elevator->queueSize = 0;
            elevator->freeAtTime = 0;
            elevator->lastPlannedFloor = 0;
            elevator->totalMovement = 0;
            elevator->passengersServed = 0;
        }
        return;
    }

    // Simulate arrival-ordered copies, but keep the caller's request order so
    // pickup/wait results can be read back by the original request index.
    PassengerRequest sortedRequests[MAX_REQUESTS];
    int sortedIndices[MAX_REQUESTS];
    int positionOfOriginal[MAX_REQUESTS];

    for (int i = 0; i < count; ++i) {
        positionOfOriginal[i] = -1;
    }

    // Dispatch and simulation share this arrivalTime/id order.
    sortRequestIndicesByArrival(workingRequests, count, sortedIndices);

    // Build the arrival-ordered workspace and the two-way index map.
    // pickupTime/waitingTime are reset to -1 so an earlier run cannot leak in.
    for (int sorted = 0; sorted < count; ++sorted) {
        const int original = sortedIndices[sorted];
        sortedRequests[sorted] = workingRequests[original];
        sortedRequests[sorted].pickupTime = -1;
        sortedRequests[sorted].waitingTime = -1;
        positionOfOriginal[original] = sorted;
    }

    for (int e = 0; e < elevatorCount; ++e) {
        Elevator& elevator = elevators[e];

        // Dispatch (PR 4) supplies the queues and assignments. Its clock and
        // last floor are planning-only, so restart from Ground/time 0 and
        // recompute them here. Movement/served counters are reset to avoid
        // double-counting work already left undone by dispatch.
        // Translate the queue from original indexes to arrival-sorted indexes,
        // dropping any index that is outside this run.
        int newQueueSize = 0;
        for (int q = 0; q < elevator.queueSize && q < MAX_REQUESTS; ++q) {
            const int oldIndex = elevator.queueRequestIndices[q];
            if (oldIndex >= 0 && oldIndex < count && positionOfOriginal[oldIndex] >= 0) {
                elevator.queueRequestIndices[newQueueSize++] = positionOfOriginal[oldIndex];
            }
        }
        elevator.queueSize = newQueueSize;
        sortQueueByArrival(elevator, sortedRequests);

        elevator.freeAtTime = 0;
        elevator.lastPlannedFloor = 0;
        elevator.totalMovement = 0;
        elevator.passengersServed = 0;

        int currentFloor = elevator.lastPlannedFloor;
        for (int q = 0; q < elevator.queueSize; ++q) {
            const int requestIndex = elevator.queueRequestIndices[q];
            PassengerRequest& request = sortedRequests[requestIndex];

            if (request.assignedElevatorId != elevator.id
                || !isSimulatableRequest(request)) {
                continue;
            }

            const int travelToPickup = floorsDistance(currentFloor, request.pickupFloor);
            const int pickupTime = std::max(request.arrivalTime, elevator.freeAtTime)
                                   + travelToPickup;
            const int travelToDestination =
                floorsDistance(request.pickupFloor, request.destinationFloor);
            const int dropoffTime = pickupTime + travelToDestination;

            request.pickupTime = pickupTime;
            request.waitingTime = pickupTime - request.arrivalTime;

            elevator.totalMovement += travelToPickup + travelToDestination;
            elevator.freeAtTime = dropoffTime;
            currentFloor = request.destinationFloor;
            elevator.lastPlannedFloor = currentFloor;
            ++elevator.passengersServed;
        }

        // Translate the executed queue back to original indexes. Snapshots
        // receive workingRequests[] in original order, so their queue lookups
        // must use the same index space.
        for (int q = 0; q < elevator.queueSize; ++q) {
            elevator.queueRequestIndices[q] = sortedIndices[elevator.queueRequestIndices[q]];
        }
    }

    for (int original = 0; original < count; ++original) {
        const int sorted = positionOfOriginal[original];
        workingRequests[original].pickupTime = sortedRequests[sorted].pickupTime;
        workingRequests[original].waitingTime = sortedRequests[sorted].waitingTime;
    }
}

void printElevatorStatus(const Elevator elevators[], int elevatorCount) {
    std::ios savedState(nullptr);
    savedState.copyfmt(std::cout);

    std::cout << "\nElevator status:\n";
    if (elevators == nullptr || elevatorCount <= 0) {
        std::cout << "  (no elevators to display)\n\n";
        std::cout.copyfmt(savedState);
        return;
    }

    std::cout << " E  | Last | Free at | Queue | Movement | Served\n";
    std::cout << "----+------+---------+-------+----------+-------\n";
    for (int i = 0; i < elevatorCount; ++i) {
        const Elevator* elevator = elevators + i;
        std::cout << " E" << elevator->id << " | "
                  << std::left << std::setw(4) << floorLabel(elevator->lastPlannedFloor) << " | "
                  << std::right << std::setw(7) << elevator->freeAtTime << " | "
                  << std::setw(5) << elevator->queueSize << " | "
                  << std::setw(8) << elevator->totalMovement << " | "
                  << std::setw(5) << elevator->passengersServed << "\n";
    }
    std::cout << "\n";

    std::cout.copyfmt(savedState);
}

void printShaftSnapshot(const Elevator elevators[], int elevatorCount,
                        const PassengerRequest requests[], int requestCount,
                        int snapshotTime) {
    std::ios savedState(nullptr);
    savedState.copyfmt(std::cout);

    int elevatorFloors[MAX_ELEVATOR_COUNT] = {};
    if (elevators != nullptr) {
        const int shownCount = (elevatorCount < MAX_ELEVATOR_COUNT)
                                   ? elevatorCount
                                   : MAX_ELEVATOR_COUNT;
        for (int e = 0; e < shownCount; ++e) {
            elevatorFloors[e] = elevatorFloorAtTime(elevators[e], requests,
                                                     requestCount, snapshotTime);
        }
    }

    std::cout << "\nShaft snapshot at t=" << snapshotTime << "\n";
    std::cout << "Floor |";
    if (elevators != nullptr) {
        for (int i = 0; i < elevatorCount; ++i) {
            const Elevator* elevator = elevators + i;
            std::cout << " E" << elevator->id << " |";
        }
    }
    std::cout << " Waiting\n";

    std::cout << "------+";
    if (elevators != nullptr) {
        for (int i = 0; i < elevatorCount; ++i) {
            std::cout << "------+";
        }
    }
    std::cout << "----------\n";

    const int displayFloors[] = {5, 4, 3, 2, 1, 0, -1};
    for (int i = 0; i < FLOOR_COUNT; ++i) {
        const int floor = displayFloors[i];
        std::cout << std::right << std::setw(2) << floorLabel(floor) << " |";

        if (elevators != nullptr) {
            for (int e = 0; e < elevatorCount; ++e) {
                const Elevator* elevator = elevators + e;
                std::string marker;
                if (e < MAX_ELEVATOR_COUNT && elevatorFloors[e] == floor) {
                    marker = "E" + std::to_string(elevator->id);
                }
                std::cout << std::left << std::setw(4) << marker << "|";
            }
        }

        std::cout << " ";
        bool printedPassenger = false;
        if (requests != nullptr) {
            const int count = boundedCount(requestCount);
            for (int r = 0; r < count; ++r) {
                const PassengerRequest& request = requests[r];
                const bool arrived = request.arrivalTime <= snapshotTime;
                const bool waiting = request.pickupTime == -1
                                     || request.pickupTime > snapshotTime;
                if (arrived && waiting && request.pickupFloor == floor) {
                    if (printedPassenger) {
                        std::cout << ", ";
                    }
                    std::cout << "P" << request.id << " -> "
                              << floorLabel(request.destinationFloor);
                    printedPassenger = true;
                }
            }
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    std::cout.copyfmt(savedState);
}

} // namespace LiftLogic
