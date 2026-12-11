// ==== VIVA NOTES ====
// File:   include/Elevator.h
// What:   Data shape for one elevator, including its dispatch queue.
// C++:    struct, fixed-size arrays, index-based storage.
// Links:  Filled by Dispatch; executed and reset by Simulation; read by the
//         status/snapshot printers and by Report.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_ELEVATOR_H
#define LIFTLOGIC_ELEVATOR_H

#include "Constants.h"

namespace LiftLogic {

struct Elevator {
    int id = 0;                     // 1-based display id.
    int lastPlannedFloor = 0;       // Ground by default.
    int freeAtTime = 0;             // Simulation time when elevator becomes free.
    // Queue stores INDEXES into the request array, not copies of requests.
    // During dispatch they are original indexes; Simulation converts them to
    // arrival-sorted indexes and back again.
    int queueRequestIndices[MAX_REQUESTS] = {};
    int queueSize = 0;
    int totalMovement = 0;          // Total floors travelled.
    int passengersServed = 0;       // Filled by Simulation, not Dispatch.
};

} // namespace LiftLogic

#endif // LIFTLOGIC_ELEVATOR_H
