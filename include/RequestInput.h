// ==== VIVA NOTES ====
// File:   include/RequestInput.h
// What:   Declarations for manual request entry (menu option 2).
// C++:    function declarations, reference output parameters, include guards.
// Links:  Implemented in src/RequestInput.cpp; called from main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_REQUEST_INPUT_H
#define LIFTLOGIC_REQUEST_INPUT_H

#include "PassengerRequest.h"

namespace LiftLogic {

bool isValidRequest(int pickupFloor, int destinationFloor, int arrivalTime);
bool addRequest(PassengerRequest requests[], int& requestCount,
                const PassengerRequest& request);
void printRequests(const PassengerRequest requests[], int requestCount);
void enterRequests(PassengerRequest requests[], int& requestCount);

} // namespace LiftLogic

#endif // LIFTLOGIC_REQUEST_INPUT_H
