// ==== VIVA NOTES ====
// File:   include/PassengerRequest.h
// What:   Data shape for one passenger request.
// C++:    struct, default member initialisers, sentinel value (-1).
// Links:  Produced by RequestInput/RequestGenerator; consumed by Dispatch,
//         Simulation, Metrics, and Report.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_PASSENGER_REQUEST_H
#define LIFTLOGIC_PASSENGER_REQUEST_H

namespace LiftLogic {

struct PassengerRequest {
    int id = 0;
    int pickupFloor = 0;
    int destinationFloor = 0;
    int arrivalTime = 0;
    int assignedElevatorId = -1; // -1 means unassigned.
    int pickupTime = -1;         // -1 means not picked up yet.
    int waitingTime = -1;        // pickupTime - arrivalTime.
};

} // namespace LiftLogic

#endif // LIFTLOGIC_PASSENGER_REQUEST_H
