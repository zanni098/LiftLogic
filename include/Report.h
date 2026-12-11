// ==== VIVA NOTES ====
// File:   include/Report.h
// What:   Declarations for saving and loading text reports.
// C++:    function declarations, std::string, array parameters.
// Links:  Implemented in src/Report.cpp; called from main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_REPORT_H
#define LIFTLOGIC_REPORT_H

#include <string>

#include "PassengerRequest.h"
#include "SimulationResult.h"

namespace LiftLogic {

// Saves a human-readable text report containing the comparison results and the
// request table. Returns false when the file cannot be opened or when the
// supplied arrays do not match their counts.
bool saveReport(const std::string& filename,
                const SimulationResult results[], int resultCount,
                const PassengerRequest requests[], int requestCount,
                int elevatorCount,
                const std::string& seedInfo);

// Opens a saved report and prints it line by line. Returns false for a missing
// or unreadable file. Empty files are reported and treated as readable.
bool loadReport(const std::string& filename);

} // namespace LiftLogic

#endif // LIFTLOGIC_REPORT_H
