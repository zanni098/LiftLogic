// ==== VIVA NOTES ====
// File:   include/WhatIf.h
// What:   Declarations for the 1/2/3-elevator what-if comparison.
// C++:    function declarations, array output parameters.
// Links:  Implemented in src/WhatIf.cpp; called from main, reusing
//         Comparison::runStrategy.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_WHATIF_H
#define LIFTLOGIC_WHATIF_H

#include "Comparison.h"
#include "Dispatch.h"
#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace LiftLogic {

// Fills results[3] for 1, 2, and 3 elevators. Each case reuses runStrategy so
// it gets a private request copy and freshly reset elevators; stored requests
// are never modified.
void runWhatIf(const PassengerRequest originalRequests[], int requestCount,
               DispatchStrategy strategy, SimulationResult results[3]);

// Prints the compact 1/2/3 elevator table required by PR 8.
void printWhatIfTable(const SimulationResult results[], int count);

} // namespace LiftLogic

#endif // LIFTLOGIC_WHATIF_H
