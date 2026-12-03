#include "Dispatch.h"

#include <algorithm>
#include <limits>

#include "Constants.h"
#include "FloorUtils.h"

namespace {

bool isAssignableRequest(const LiftLogic::PassengerRequest& request) {
    return LiftLogic::isValidFloor(request.pickupFloor)
        && LiftLogic::isValidFloor(request.destinationFloor)
        && request.pickupFloor != request.destinationFloor
        && request.arrivalTime >= 0
        && request.arrivalTime <= LiftLogic::MAX_ARRIVAL_TIME;
}

bool hasElevators(const LiftLogic::Elevator elevators[], int elevatorCount) {
    return elevators != nullptr
        && elevatorCount > 0
        && elevatorCount <= LiftLogic::MAX_ELEVATOR_COUNT;
}

LiftLogic::Elevator* chooseByDistance(LiftLogic::Elevator* elevators,
                                      int elevatorCount,
                                      int pickupFloor) {
    LiftLogic::Elevator* best = nullptr;
    int bestDistance = std::numeric_limits<int>::max();

    for (LiftLogic::Elevator* e = elevators; e < elevators + elevatorCount; ++e) {
        if (e->id <= 0) {
            continue;
        }

        const int distance = LiftLogic::floorsDistance(e->lastPlannedFloor, pickupFloor);
        if (best == nullptr
            || distance < bestDistance
            || (distance == bestDistance && e->id < best->id)) {
            best = e;
            bestDistance = distance;
        }
    }

    return best;
}

LiftLogic::Elevator* chooseByEstimate(LiftLogic::Elevator* elevators,
                                      int elevatorCount,
                                      int pickupFloor,
                                      int arrivalTime) {
    LiftLogic::Elevator* best = nullptr;
    int bestEstimate = std::numeric_limits<int>::max();

    for (LiftLogic::Elevator* e = elevators; e < elevators + elevatorCount; ++e) {
        if (e->id <= 0) {
            continue;
        }

        const int estimate = LiftLogic::estimatePickupTime(*e, pickupFloor, arrivalTime);
        if (best == nullptr
            || estimate < bestEstimate
            || (estimate == bestEstimate && e->id < best->id)) {
            best = e;
            bestEstimate = estimate;
        }
    }

    return best;
}

void applyAssignment(LiftLogic::PassengerRequest& request,
                     int requestIndex,
                     LiftLogic::Elevator* chosen) {
    if (chosen == nullptr || chosen->queueSize >= LiftLogic::MAX_REQUESTS) {
        return;
    }

    const int pickupTime = LiftLogic::estimatePickupTime(
        *chosen, request.pickupFloor, request.arrivalTime);
    const int travelToDestination =
        LiftLogic::floorsDistance(request.pickupFloor, request.destinationFloor);

    request.assignedElevatorId = chosen->id;

    chosen->queueRequestIndices[chosen->queueSize] = requestIndex;
    ++chosen->queueSize;

    // Planning state only. PR 5 owns waitingTime, totalMovement, and
    // passengersServed so those counters are not double-counted.
    const long long dropoffTime =
        static_cast<long long>(pickupTime) + travelToDestination;
    const long long maxInt = std::numeric_limits<int>::max();
    chosen->freeAtTime = (dropoffTime > maxInt)
                             ? static_cast<int>(maxInt)
                             : static_cast<int>(dropoffTime);
    chosen->lastPlannedFloor = request.destinationFloor;
}

} // namespace

namespace LiftLogic {

int estimatePickupTime(const Elevator& elevator, int pickupFloor, int arrivalTime) {
    const long long readyTime =
        std::max<long long>(arrivalTime, elevator.freeAtTime);
    const long long estimate =
        readyTime + floorsDistance(elevator.lastPlannedFloor, pickupFloor);
    const long long maxInt = std::numeric_limits<int>::max();
    return (estimate > maxInt) ? static_cast<int>(maxInt)
                               : static_cast<int>(estimate);
}

void assignRoundRobin(PassengerRequest requests[], int requestCount,
                      Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    for (int i = 0; i < requestCount && i < MAX_REQUESTS; ++i) {
        if (!isAssignableRequest(requests[i])) {
            continue;
        }

        Elevator* chosen = elevators + (i % elevatorCount);
        applyAssignment(requests[i], i, chosen);
    }
}

void assignDistanceOnly(PassengerRequest requests[], int requestCount,
                        Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    for (int i = 0; i < requestCount && i < MAX_REQUESTS; ++i) {
        if (!isAssignableRequest(requests[i])) {
            continue;
        }

        Elevator* chosen = chooseByDistance(elevators, elevatorCount, requests[i].pickupFloor);
        applyAssignment(requests[i], i, chosen);
    }
}

void assignLiftLogic(PassengerRequest requests[], int requestCount,
                     Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    for (int i = 0; i < requestCount && i < MAX_REQUESTS; ++i) {
        if (!isAssignableRequest(requests[i])) {
            continue;
        }

        Elevator* chosen = chooseByEstimate(
            elevators, elevatorCount, requests[i].pickupFloor, requests[i].arrivalTime);
        applyAssignment(requests[i], i, chosen);
    }
}

void assignRequests(PassengerRequest requests[], int requestCount,
                    Elevator elevators[], int elevatorCount,
                    DispatchStrategy strategy) {
    switch (strategy) {
        case DispatchStrategy::RoundRobin:
            assignRoundRobin(requests, requestCount, elevators, elevatorCount);
            break;
        case DispatchStrategy::DistanceOnly:
            assignDistanceOnly(requests, requestCount, elevators, elevatorCount);
            break;
        case DispatchStrategy::LiftLogicHeuristic:
            assignLiftLogic(requests, requestCount, elevators, elevatorCount);
            break;
        default:
            break;
    }
}

} // namespace LiftLogic
