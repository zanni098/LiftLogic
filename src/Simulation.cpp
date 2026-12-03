#include "Simulation.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>

#include "Constants.h"
#include "FloorUtils.h"

namespace {

bool comesBeforeArrival(const LiftLogic::PassengerRequest& left,
                        const LiftLogic::PassengerRequest& right) {
    if (left.arrivalTime != right.arrivalTime) {
        return left.arrivalTime < right.arrivalTime;
    }
    return left.id < right.id;
}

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
        while (j >= 0 && comesBeforeArrival(requests[keyIndex],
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
        while (j >= 0 && comesBeforeArrival(requests[keyIndex], requests[ordered[j]])) {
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
    for (int i = 1; i < count; ++i) {
        const PassengerRequest key = requests[i];
        int j = i - 1;
        while (j >= 0 && comesBeforeArrival(key, requests[j])) {
            requests[j + 1] = requests[j];
            --j;
        }
        requests[j + 1] = key;
    }
}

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
        sortedIndices[i] = i;
        positionOfOriginal[i] = -1;
    }

    // Insertion sort of index pairs: arrivalTime first, id for ties.
    for (int i = 1; i < count; ++i) {
        const int keyIndex = sortedIndices[i];
        int j = i - 1;
        while (j >= 0 && comesBeforeArrival(workingRequests[keyIndex],
                                            workingRequests[sortedIndices[j]])) {
            sortedIndices[j + 1] = sortedIndices[j];
            --j;
        }
        sortedIndices[j + 1] = keyIndex;
    }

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

        // Restore queue indices to the caller's original request order.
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
