// ==== VIVA NOTES ====
// File:   src/RequestGenerator.cpp
// What:   Seeded traffic generation for the three patterns.
// C++:    std::srand/std::rand, modulo arithmetic, enum class switch.
// Links:  Appends generated requests to the array owned by main; ids continue
//         from the existing count.
// ==== END VIVA NOTES ====

#include "RequestGenerator.h"

#include <cstdlib>
#include <iostream>

#include "Constants.h"
#include "RequestInput.h"

namespace {

struct FloorPair {
    int pickup;
    int destination;
};

int randomFloor(int low, int high) {
    return low + std::rand() % (high - low + 1);
}

bool chance70() {
    return std::rand() % 100 < 70;
}

// Every pattern returns a distinct, valid floor pair so isValidRequest passes.
FloorPair randomDistinctFloorPair(LiftLogic::TrafficPattern pattern) {
    using LiftLogic::TrafficPattern;

    if (pattern == TrafficPattern::MorningPeak) {
        // Most arrivals start at B/G and head up to a lecture floor.
        const int pickup = chance70() ? randomFloor(LiftLogic::MIN_FLOOR, 0)
                                      : randomFloor(LiftLogic::MIN_FLOOR,
                                                    LiftLogic::MAX_FLOOR);
        int destination = chance70() ? randomFloor(1, LiftLogic::MAX_FLOOR)
                                     : randomFloor(LiftLogic::MIN_FLOOR,
                                                   LiftLogic::MAX_FLOOR);
        if (destination == pickup) {
            destination = (pickup == LiftLogic::MAX_FLOOR)
                              ? pickup - 1
                              : pickup + 1;
        }
        return {pickup, destination};
    }

    if (pattern == TrafficPattern::ClassChangeover) {
        if (chance70()) {
            // Students leave upper floors for Ground or the Basement.
            const int pickup = randomFloor(1, LiftLogic::MAX_FLOOR);
            const int destination =
                randomFloor(LiftLogic::MIN_FLOOR, pickup - 1);
            return {pickup, destination};
        }

        // Remaining requests travel upward, still inside the valid range.
        const int pickup = randomFloor(LiftLogic::MIN_FLOOR,
                                       LiftLogic::MAX_FLOOR - 1);
        const int destination = randomFloor(pickup + 1, LiftLogic::MAX_FLOOR);
        return {pickup, destination};
    }

    // Plain Random pattern: uniform floors, retry on an equal pair.
    for (int attempt = 0; attempt < 32; ++attempt) {
        const int pickup = randomFloor(LiftLogic::MIN_FLOOR, LiftLogic::MAX_FLOOR);
        const int destination = randomFloor(LiftLogic::MIN_FLOOR, LiftLogic::MAX_FLOOR);
        if (pickup != destination) {
            return {pickup, destination};
        }
    }
    return {LiftLogic::MIN_FLOOR, 0};
}

int nextArrivalStep(LiftLogic::TrafficPattern pattern) {
    using LiftLogic::TrafficPattern;

    switch (pattern) {
        case TrafficPattern::MorningPeak:
            return 1 + std::rand() % 4; // 1..4
        case TrafficPattern::ClassChangeover:
            return std::rand() % 3;     // 0..2
        case TrafficPattern::Random:
        default:
            return std::rand() % 4;     // 0..3
    }
}

} // namespace

namespace LiftLogic {

void generateRequests(PassengerRequest requests[], int& requestCount,
                      int count, int seed, TrafficPattern pattern) {
    if (requests == nullptr || count <= 0 || requestCount < 0
        || requestCount >= MAX_REQUESTS) {
        return;
    }

    const int remaining = MAX_REQUESTS - requestCount;
    const int toGenerate = (count < remaining) ? count : remaining;

    // Reset the global generator so a fixed seed always replays the same run.
    // Requests are APPENDED: ids and the existing count are preserved.
    std::srand(static_cast<unsigned int>(seed));

    // Arrival times are cumulative steps, so the generated list is always in
    // non-decreasing arrival order (but dispatch/simulation sort anyway).
    int previousArrival = 0;
    for (int i = 0; i < toGenerate; ++i) {
        previousArrival += nextArrivalStep(pattern);
        const FloorPair pair = randomDistinctFloorPair(pattern);

        PassengerRequest request;
        request.id = requestCount + 1;
        request.pickupFloor = pair.pickup;
        request.destinationFloor = pair.destination;
        request.arrivalTime = previousArrival;
        request.assignedElevatorId = -1;
        request.pickupTime = -1;
        request.waitingTime = -1;

        // Defensive guard: generated pairs are already valid, but never store
        // a request that fails the shared validation rule.
        if (!isValidRequest(request.pickupFloor, request.destinationFloor,
                            request.arrivalTime)) {
            request.pickupFloor = MIN_FLOOR;
            request.destinationFloor = 0;
        }

        requests[requestCount] = request;
        ++requestCount;
    }
}

void printTrafficPatternMenu() {
    std::cout << "\nTraffic pattern:\n";
    std::cout << "1. Random (uniform floors, arrival +0..3)\n";
    std::cout << "2. Morning peak (mostly B/G upward, arrival +1..4)\n";
    std::cout << "3. Class changeover (mostly downward, arrival +0..2)\n";
    std::cout << "Choice: ";
}

} // namespace LiftLogic
