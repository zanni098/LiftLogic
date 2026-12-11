// ==== VIVA NOTES ====
// File:   include/SimulationResult.h
// What:   One row of a strategy-comparison table.
// C++:    struct, std::string, double vs int.
// Links:  Produced by Metrics/Comparison; printed by Metrics and saved by
//         Report.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_SIMULATION_RESULT_H
#define LIFTLOGIC_SIMULATION_RESULT_H

#include <string>

namespace LiftLogic {

struct SimulationResult {
    std::string strategyName;      // "Round-robin", "Distance-only", ...
    double averageWait = 0.0;      // double so 2.60 is not rounded to 2.
    int maxWait = 0;               // Worst single passenger wait.
    int totalMovement = 0;         // Floors travelled by all elevators.
    int passengersServed = 0;      // Requests with a real (>= 0) wait.
};

} // namespace LiftLogic

#endif // LIFTLOGIC_SIMULATION_RESULT_H
