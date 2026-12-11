// ==== VIVA NOTES ====
// File:   src/FloorUtils.cpp
// What:   Implementation of the floor helpers.
// C++:    constexpr constants, std::abs, std::to_string.
// Links:  Called by Dispatch, Simulation, RequestInput, RequestGenerator,
//         Report, and main.
// ==== END VIVA NOTES ====

#include "FloorUtils.h"

#include <cstdlib>
#include <string>

#include "Constants.h"

namespace LiftLogic {

bool isValidFloor(int floor) {
    return floor >= MIN_FLOOR && floor <= MAX_FLOOR;
}

int floorToIndex(int floor) {
    // Basement indexing: floor -1 maps to index 0, ..., floor 5 maps to index 6.
    return floor - MIN_FLOOR;
}

std::string floorLabel(int floor) {
    if (floor == -1) return "B";
    if (floor == 0) return "G";
    return std::to_string(floor);
}

int floorsDistance(int fromFloor, int toFloor) {
    return std::abs(fromFloor - toFloor);
}

} // namespace LiftLogic
