// ==== VIVA NOTES ====
// File:   src/Dispatch.cpp
// What:   Assigns each request to an elevator and builds its queue.
// C++:    plain arrays, pointers, enum class switch, anonymous-namespace
//         helpers, long long overflow guard.
// Links:  Reads passenger data and writes assignedElevatorId plus queue
//         indexes; Simulation later executes those queues.
// ==== END VIVA NOTES ====

#include "Dispatch.h"

#include <algorithm>
#include <limits>

#include "Constants.h"
#include "FloorUtils.h"
#include "RequestOrder.h"

namespace {

int boundedRequestCount(int requestCount) {
    if (requestCount <= 0) {
        return 0;
    }
    return (requestCount < LiftLogic::MAX_REQUESTS)
               ? requestCount
               : LiftLogic::MAX_REQUESTS;
}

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

// Distance-only helper: pick the elevator whose last planned floor is closest
// to the pickup floor. Ties go to the lower id so the result is deterministic.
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

// LiftLogic helper: pick the elevator with the smallest estimated pickup time.
// The estimate is max(arrival, freeAtTime) + distance(lastFloor, pickup), so it
// considers both passenger timing and elevator position. Ties -> lower id.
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

// Record one assignment. Dispatch is PLANNING ONLY:
//   - marks which elevator owns the request
//   - appends the request index to that elevator's queue
//   - advances the elevator's planning clock/floor for later estimates
// It deliberately does NOT set pickupTime, waitingTime, totalMovement, or
// passengersServed; Simulation owns those so work is never counted twice.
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

// Shared estimate used by the LiftLogic heuristic and by applyAssignment.
// Example: elevator free at t=4 on floor 4, request arrives at t=2 on floor 1:
//   max(2, 4) + |4 - 1| = 4 + 3 = 7  -> expected pickup at t=7.
// The long long intermediate avoids overflow before the clamp to int.
int estimatePickupTime(const Elevator& elevator, int pickupFloor, int arrivalTime) {
    const long long readyTime =
        std::max<long long>(arrivalTime, elevator.freeAtTime);
    const long long estimate =
        readyTime + floorsDistance(elevator.lastPlannedFloor, pickupFloor);
    const long long maxInt = std::numeric_limits<int>::max();
    return (estimate > maxInt) ? static_cast<int>(maxInt)
                               : static_cast<int>(estimate);
}

// Strategy 1 - Round-robin: rotate through E1, E2, E3. Ignores location and
// workload; useful as a simple baseline. Positions count valid requests only,
// so skipped invalid requests cannot shift the rotation.
void assignRoundRobin(PassengerRequest requests[], int requestCount,
                      Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    const int count = boundedRequestCount(requestCount);
    int order[MAX_REQUESTS];
    sortRequestIndicesByArrival(requests, count, order);

    for (int position = 0; position < count; ++position) {
        const int index = order[position];
        PassengerRequest& request = requests[index];
        if (!isAssignableRequest(request)) {
            continue;
        }

        Elevator* chosen = elevators + (position % elevatorCount);
        applyAssignment(request, index, chosen);
    }
}

// Strategy 2 - Distance-only: choose the closest elevator, ignoring how busy
// it already is. A good illustration of why "nearest" is not always best.
void assignDistanceOnly(PassengerRequest requests[], int requestCount,
                        Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    const int count = boundedRequestCount(requestCount);
    int order[MAX_REQUESTS];
    sortRequestIndicesByArrival(requests, count, order);

    for (int position = 0; position < count; ++position) {
        const int index = order[position];
        PassengerRequest& request = requests[index];
        if (!isAssignableRequest(request)) {
            continue;
        }

        Elevator* chosen = chooseByDistance(elevators, elevatorCount, request.pickupFloor);
        applyAssignment(request, index, chosen);
    }
}

// Strategy 3 - LiftLogic heuristic: choose the elevator with the earliest
// estimated pickup, combining current position and free time. This is the
// default strategy, but it is a heuristic, not a guaranteed optimum.
void assignLiftLogic(PassengerRequest requests[], int requestCount,
                     Elevator elevators[], int elevatorCount) {
    if (requests == nullptr || !hasElevators(elevators, elevatorCount)) {
        return;
    }

    const int count = boundedRequestCount(requestCount);
    int order[MAX_REQUESTS];
    sortRequestIndicesByArrival(requests, count, order);

    for (int position = 0; position < count; ++position) {
        const int index = order[position];
        PassengerRequest& request = requests[index];
        if (!isAssignableRequest(request)) {
            continue;
        }

        Elevator* chosen = chooseByEstimate(
            elevators, elevatorCount, request.pickupFloor, request.arrivalTime);
        applyAssignment(request, index, chosen);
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
