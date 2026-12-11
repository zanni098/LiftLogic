// ==== VIVA NOTES ====
// File:   include/Simulation.h
// What:   Declarations for running queues and printing status/snapshots.
// C++:    function declarations, array parameters, const-correctness.
// Links:  Implemented in src/Simulation.cpp; called by Comparison, WhatIf,
//         and main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_SIMULATION_H
#define LIFTLOGIC_SIMULATION_H

#include "Elevator.h"
#include "PassengerRequest.h"

namespace LiftLogic {

// Sorts a working request copy by arrivalTime, then by id for ties. Dispatch
// uses the same ordering rule (RequestOrder.h) so assignment matches the clock.
void sortRequestsByArrival(PassengerRequest requests[], int requestCount);

// Consumes the queues prepared by dispatch and fills pickup/wait times,
// movement, served counts, and the final elevator clock/position. Requests
// are processed in arrival order on internal copies; results are written back
// to workingRequests by their original index. The stored request list is
// never modified by this function.
void runSimulation(PassengerRequest workingRequests[], int requestCount,
                   Elevator elevators[], int elevatorCount);

// Prints last floor, free time, queue size, movement, and served count.
void printElevatorStatus(const Elevator elevators[], int elevatorCount);

// Prints floors 5..B top-down with elevator markers and waiting passengers.
void printShaftSnapshot(const Elevator elevators[], int elevatorCount,
                        const PassengerRequest requests[], int requestCount,
                        int snapshotTime);

} // namespace LiftLogic

#endif // LIFTLOGIC_SIMULATION_H
