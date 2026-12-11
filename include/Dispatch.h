// ==== VIVA NOTES ====
// File:   include/Dispatch.h
// What:   Declarations for the three dispatch strategies.
// C++:    enum class, function declarations, array parameters.
// Links:  Implemented in src/Dispatch.cpp; used by Comparison and main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_DISPATCH_H
#define LIFTLOGIC_DISPATCH_H

#include "Elevator.h"
#include "PassengerRequest.h"

namespace LiftLogic {

enum class DispatchStrategy {
    RoundRobin,
    DistanceOnly,
    LiftLogicHeuristic
};

// T_pickup(e) = max(arrivalTime, freeAtTime) + |lastPlannedFloor - pickupFloor|.
// This is the shared estimate used by the LiftLogic heuristic. It is a heuristic,
// not a guaranteed optimal dispatch rule.
int estimatePickupTime(const Elevator& elevator, int pickupFloor, int arrivalTime);

// The request array is non-const so the chosen elevator id is written back to
// the working copy. Callers in later PRs pass a copy of the stored requests.
// All strategies process requests in arrival order (arrivalTime, then id), so
// assignment matches the simulation clock even when requests were entered out
// of chronological order. Original array positions are preserved for results.
void assignRoundRobin(PassengerRequest requests[], int requestCount,
                      Elevator elevators[], int elevatorCount);

void assignDistanceOnly(PassengerRequest requests[], int requestCount,
                        Elevator elevators[], int elevatorCount);

void assignLiftLogic(PassengerRequest requests[], int requestCount,
                     Elevator elevators[], int elevatorCount);

void assignRequests(PassengerRequest requests[], int requestCount,
                    Elevator elevators[], int elevatorCount,
                    DispatchStrategy strategy);

} // namespace LiftLogic

#endif // LIFTLOGIC_DISPATCH_H
