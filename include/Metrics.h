// ==== VIVA NOTES ====
// File:   include/Metrics.h
// What:   Declarations for result metrics and the comparison table printer.
// C++:    function declarations, std::string, array parameters.
// Links:  Implemented in src/Metrics.cpp; called by Comparison and main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_METRICS_H
#define LIFTLOGIC_METRICS_H

#include <string>

#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace LiftLogic {

// Builds a SimulationResult from per-request waits. A request with
// waitingTime >= 0 is counted as served; -1 means unserved and is ignored.
// When no request data is available (requestCount <= 0), passengersServed is
// used as a fallback for the served-passenger count.
SimulationResult computeResult(const std::string& strategyName,
                               const PassengerRequest requests[],
                               int requestCount,
                               int totalMovement,
                               int passengersServed);

// Prints one result as labelled metrics in a fixed order.
void printResult(const SimulationResult& result);

// Prints an 80-column-friendly comparison table for multiple results.
void printComparisonTable(const SimulationResult results[], int count);

} // namespace LiftLogic

#endif // LIFTLOGIC_METRICS_H
