// ==== VIVA NOTES ====
// File:   include/RequestOrder.h
// What:   The single arrival-order rule shared by dispatch and simulation.
// C++:    inline functions, insertion sort, plain arrays.
// Links:  Used by Dispatch and Simulation; guarantees order independence.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_REQUEST_ORDER_H
#define LIFTLOGIC_REQUEST_ORDER_H

#include "Constants.h"
#include "PassengerRequest.h"

namespace LiftLogic {

// True when left should be processed before right: earlier arrival, then lower id.
inline bool comesBeforeArrival(const PassengerRequest& left,
                               const PassengerRequest& right) {
    if (left.arrivalTime != right.arrivalTime) {
        return left.arrivalTime < right.arrivalTime;
    }
    return left.id < right.id;
}

// Fills indices[0..count-1] with request positions in arrival order.
// The shared rule keeps dispatch and simulation on the same sequence.
inline void sortRequestIndicesByArrival(const PassengerRequest requests[],
                                        int requestCount,
                                        int indices[]) {
    if (requests == nullptr || indices == nullptr || requestCount <= 0) {
        return;
    }

    const int count = (requestCount < MAX_REQUESTS) ? requestCount : MAX_REQUESTS;
    for (int i = 0; i < count; ++i) {
        indices[i] = i;
    }

    for (int i = 1; i < count; ++i) {
        const int keyIndex = indices[i];
        int j = i - 1;
        while (j >= 0 && comesBeforeArrival(requests[keyIndex],
                                            requests[indices[j]])) {
            indices[j + 1] = indices[j];
            --j;
        }
        indices[j + 1] = keyIndex;
    }
}

} // namespace LiftLogic

#endif // LIFTLOGIC_REQUEST_ORDER_H
