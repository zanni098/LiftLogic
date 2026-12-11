// ==== VIVA NOTES ====
// File:   include/Comparison.h
// What:   Declarations for running all three strategies fairly.
// C++:    function declarations, array output parameters.
// Links:  Implemented in src/Comparison.cpp. runAllStrategies supplies the
//         three rows used by main and Report; runStrategy is reused by WhatIf.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_COMPARISON_H
#define LIFTLOGIC_COMPARISON_H

#include <string>

#include "Dispatch.h"
#include "Metrics.h" // printComparisonTable is reused from PR 3.
#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace LiftLogic {

// Runs one dispatch strategy on a private working copy of the original
// requests. A fresh elevator array is used for every call, so the stored
// request list and any previous elevator state cannot affect the result.
SimulationResult runStrategy(const std::string& strategyName,
                             DispatchStrategy strategy,
                             const PassengerRequest originalRequests[],
                             int requestCount,
                             int elevatorCount);

// Fills results[3] in the fixed comparison order required by PR 6:
// Round-robin, Distance-only, then LiftLogic heuristic.
void runAllStrategies(const PassengerRequest originalRequests[],
                      int requestCount,
                      int elevatorCount,
                      SimulationResult results[3]);

// The comparison table printer is LiftLogic::printComparisonTable from
// Metrics.h (PR 3); there is intentionally no second definition here.

} // namespace LiftLogic

#endif // LIFTLOGIC_COMPARISON_H
