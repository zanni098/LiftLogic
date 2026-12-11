// ==== VIVA NOTES ====
// File:   include/FloorUtils.h
// What:   Floor helpers: validation, distance, labels, index mapping.
// C++:    function declarations, include guards, std::string return type.
// Links:  Used by Dispatch, Simulation, RequestInput, RequestGenerator,
//         Report, and main.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_FLOOR_UTILS_H
#define LIFTLOGIC_FLOOR_UTILS_H

#include <string>

namespace LiftLogic {

bool isValidFloor(int floor);
int floorToIndex(int floor);      // Converts -1..5 to 0..6 for array indexing.
std::string floorLabel(int floor); // Converts -1->B, 0->G, 1..5->"1".."5".
int floorsDistance(int fromFloor, int toFloor);

} // namespace LiftLogic

#endif // LIFTLOGIC_FLOOR_UTILS_H
