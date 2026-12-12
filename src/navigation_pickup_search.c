#include "navigation_search.h"
#include "pickup_navigation.h"

s32 navigationHealthPickupCount;
u16 pickupPathStamp = 0;

s32 findPickupNavigationPath(s16 *path, s16 *selectedPickup, s16 start) {
    s16 head, current;
    s16 cursor;
    s32 remaining;

    if (!SEARCH_NODE(start).enabled || !hasAvailableNavigationHealthPickup()) {
        return 0;
    }
    SEARCH_NODE(start).cost = 0;
    ++pickupPathStamp;
    SEARCH_NODE(start).depth = 0;
    SEARCH_NODE(start).stamp = pickupPathStamp;
    SEARCH_NODE(start).searchState = NAV_SEARCH_OPEN;
    SEARCH_NODE(start).parent = -1;
    SEARCH_NODE(start).previous = -1;
    SEARCH_NODE(start).next = -1;

    head = start;
    remaining = NAV_SEARCH_VISIT_LIMIT - 1;
    do {
        s32 i, j;
        if (head < 0) {
            *selectedPickup = -1;
            return 0;
        }
        current = head;
        head = SEARCH_NODE(current).next;
        if (head >= 0) {
            SEARCH_NODE(head).previous = -1;
        }
        SEARCH_NODE(current).searchState = NAV_SEARCH_CLOSED;
        for (j = navigationHealthPickupCount - 1; j >= 0; --j) {
            if (current == navigationHealthPickups[j].node && navigationHealthPickups[j].pickup->pickup.state == PICKUP_AVAILABLE) {
                u8 count;
                *selectedPickup = j;
                count = SEARCH_NODE(current).depth + 1;
                if (count > NAV_PATH_CAPACITY) {
                    count = NAV_PATH_CAPACITY;
                }
                cursor = current;
                for (i = count - 1; cursor >= 0; --i) {
                    path[i] = cursor;
                    cursor = SEARCH_NODE(cursor).parent;
                }
                return count;
            }
        }
        for (i = SEARCH_NODE(current).edgeCount - 1; i >= 0; --i) {
            s16 neighbor = SEARCH_NODE(current).edges[i].neighbor;
            u16 cost;
            if (!SEARCH_NODE(neighbor).enabled) {
                continue;
            }
            cost = SEARCH_NODE(current).cost + SEARCH_NODE(current).edges[i].cost;
            QUEUE_NAVIGATION_NEIGHBOR(head, current, neighbor, cost, pickupPathStamp, cursor);
        }
    } while (remaining-- > 0);
    return 0;
}
