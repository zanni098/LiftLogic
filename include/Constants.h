// ==== VIVA NOTES ====
// File:   include/Constants.h
// What:   Building-wide constants shared by every module.
// C++:    constexpr (compile-time constants), namespaces.
// Links:  Included by almost every file. Changing a value here changes the
//         whole simulation: floors, limits, elevator count.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_CONSTANTS_H
#define LIFTLOGIC_CONSTANTS_H

namespace LiftLogic {

// Building model: Basement (-1), Ground (0), Floors 1-5.
constexpr int MIN_FLOOR = -1;
constexpr int MAX_FLOOR = 5;
constexpr int FLOOR_COUNT = MAX_FLOOR - MIN_FLOOR + 1; // 7 levels

constexpr int DEFAULT_ELEVATOR_COUNT = 2;
constexpr int MAX_ELEVATOR_COUNT = 3;
constexpr int MAX_REQUESTS = 100;

// Largest accepted arrival time. Keeps every wait/movement calculation well
// inside int range even with MAX_REQUESTS queued trips (about 11.5 days).
constexpr int MAX_ARRIVAL_TIME = 1000000;

} // namespace LiftLogic

#endif // LIFTLOGIC_CONSTANTS_H
