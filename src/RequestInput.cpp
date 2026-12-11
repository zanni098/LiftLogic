// ==== VIVA NOTES ====
// File:   src/RequestInput.cpp
// What:   Manual request entry with validation and re-prompting.
// C++:    loops, std::getline/std::istringstream, references, anonymous
//         namespace helpers.
// Links:  Calls validation helpers and updates the shared request array and
//         count owned by main.
// ==== END VIVA NOTES ====

#include "RequestInput.h"

#include <iostream>
#include <sstream>
#include <string>

#include "Constants.h"
#include "FloorUtils.h"

namespace {

// Read one whole line and parse it as exactly one integer. Trailing characters
// ("1x", "1 2", "1.5") make the read fail instead of silently becoming 1.
bool readInt(const std::string& prompt, int& value) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::istringstream stream(line);
    if (!(stream >> value)) {
        return false;
    }

    std::string extra;
    if (stream >> extra) {
        return false;
    }
    return true;
}

// Keep re-prompting until the input is a number inside [minValue, maxValue].
// EOF is different: there is no more input, so return false to the caller.
bool readIntInRange(const std::string& prompt, int minValue, int maxValue, int& value) {
    while (true) {
        if (!readInt(prompt, value)) {
            if (std::cin.eof()) {
                std::cout << "\nInput closed. Returning to menu.\n";
                return false;
            }
            std::cout << "Invalid number. Please try again.\n";
            continue;
        }

        if (value < minValue || value > maxValue) {
            std::cout << "Please enter a value from " << minValue << " to " << maxValue << ".\n";
            continue;
        }
        return true;
    }
}

// Floors are ordinary integers but restricted to B=-1, G=0, 1..5.
bool readFloor(const std::string& prompt, int& floor) {
    while (true) {
        if (!readInt(prompt, floor)) {
            if (std::cin.eof()) {
                std::cout << "\nInput closed. Returning to menu.\n";
                return false;
            }
            std::cout << "Invalid floor. Use B=-1, G=0, or 1-5.\n";
            continue;
        }

        if (!LiftLogic::isValidFloor(floor)) {
            std::cout << "Invalid floor. Use B=-1, G=0, or 1-5.\n";
            continue;
        }
        return true;
    }
}

} // namespace

namespace LiftLogic {

bool isValidRequest(int pickupFloor, int destinationFloor, int arrivalTime) {
    return isValidFloor(pickupFloor)
        && isValidFloor(destinationFloor)
        && pickupFloor != destinationFloor
        && arrivalTime >= 0
        && arrivalTime <= MAX_ARRIVAL_TIME;
}

bool addRequest(PassengerRequest requests[], int& requestCount,
                const PassengerRequest& request) {
    if (requestCount < 0 || requestCount >= MAX_REQUESTS) {
        return false;
    }

    requests[requestCount] = request;
    ++requestCount;
    return true;
}

void printRequests(const PassengerRequest requests[], int requestCount) {
    if (requestCount <= 0) {
        std::cout << "\nNo passenger requests stored yet.\n\n";
        return;
    }

    std::cout << "\nStored passenger requests (" << requestCount << "):\n";
    std::cout << " ID | Pickup | Destination | Arrival\n";
    std::cout << "----+--------+-------------+--------\n";
    for (int i = 0; i < requestCount; ++i) {
        const PassengerRequest& request = requests[i];
        std::cout << " " << request.id
                  << "  | " << floorLabel(request.pickupFloor)
                  << "      | " << floorLabel(request.destinationFloor)
                  << "           | " << request.arrivalTime << "\n";
    }
    std::cout << "\n";
}

// Menu option 2. Adds requests one by one; invalid input is re-prompted,
// duplicate-floor requests are rejected and retried, and ids continue from
// the existing requestCount so the stored list keeps unique ids.
void enterRequests(PassengerRequest requests[], int& requestCount) {
    const int remaining = MAX_REQUESTS - requestCount;
    if (remaining <= 0) {
        std::cout << "\nRequest limit reached (" << MAX_REQUESTS << " requests).\n\n";
        return;
    }

    int requestedCount = 0;
    if (!readIntInRange("\nHow many requests would you like to add? (1-"
                            + std::to_string(remaining) + "): ",
                        1, remaining, requestedCount)) {
        return;
    }

    for (int added = 0; added < requestedCount;) {
        std::cout << "\nRequest " << (added + 1) << " of " << requestedCount << ":\n";

        PassengerRequest request;
        if (!readFloor("Pickup floor (B=-1, G=0, 1-5): ", request.pickupFloor)) {
            return;
        }
        if (!readFloor("Destination floor (B=-1, G=0, 1-5): ", request.destinationFloor)) {
            return;
        }
        if (!readIntInRange("Arrival time (0-" + std::to_string(MAX_ARRIVAL_TIME) + "): ",
                            0, MAX_ARRIVAL_TIME, request.arrivalTime)) {
            return;
        }

        if (!isValidRequest(request.pickupFloor, request.destinationFloor, request.arrivalTime)) {
            std::cout << "Rejected: pickup and destination floors must be different.\n";
            continue;
        }

        request.id = requestCount + 1;
        if (!addRequest(requests, requestCount, request)) {
            std::cout << "Rejected: request limit reached.\n";
            return;
        }

        std::cout << "Added request #" << request.id << ".\n";
        ++added;
    }

    printRequests(requests, requestCount);
}

} // namespace LiftLogic
