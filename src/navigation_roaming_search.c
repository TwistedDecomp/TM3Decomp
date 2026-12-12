#include "game_random.h"
#include "navigation_search.h"


u16 roamingPathStamp = 0;

s32 findRoamingNavigationPath(s16 *path, s16 start, s16 length) {
    s16 head, last;
    s16 cursor;
    s32 remaining;

    if (!SEARCH_NODE(start).enabled) {
        return 0;
    }
    SEARCH_NODE(start).cost = 0;
    ++roamingPathStamp;
    SEARCH_NODE(start).depth = 0;
    SEARCH_NODE(start).stamp = roamingPathStamp;
    SEARCH_NODE(start).searchState = NAV_SEARCH_OPEN;
    SEARCH_NODE(start).parent = -1;
    SEARCH_NODE(start).previous = -1;
    SEARCH_NODE(start).next = -1;

    head = start;
    last = -1;
    remaining = NAV_SEARCH_VISIT_LIMIT - 1;
    do {
        s32 i;
        s32 count;
        if (head < 0) {
            if (last < 0) {
                return 0;
            }
            count = SEARCH_NODE(last).depth + 1;
            if (count > NAV_PATH_CAPACITY) {
                count = NAV_PATH_CAPACITY;
            }
            i = count - 1;
            cursor = last;
            while (cursor >= 0) {
                path[i--] = cursor;
                cursor = SEARCH_NODE(cursor).parent;
            }
            return count;
        }
        count = SEARCH_NODE(head).depth + 1;
        if (count >= length) {
            if (count > NAV_PATH_CAPACITY) {
                count = NAV_PATH_CAPACITY;
            }
            i = count - 1;
            cursor = head;
            while (cursor >= 0) {
                path[i--] = cursor;
                cursor = SEARCH_NODE(cursor).parent;
            }
            return count;
        }
        last = head;
        head = SEARCH_NODE(head).next;
        if (head >= 0) {
            SEARCH_NODE(head).previous = -1;
        }
        SEARCH_NODE(last).searchState = NAV_SEARCH_CLOSED;
        for (i = SEARCH_NODE(last).edgeCount - 1; i >= 0; --i) {
            s16 neighbor = SEARCH_NODE(last).edges[i].neighbor;
            u16 cost;
            if (!SEARCH_NODE(neighbor).enabled) {
                continue;
            }
            cost = SEARCH_NODE(last).cost + (nextGameRandom() % 4096);
            QUEUE_NAVIGATION_NEIGHBOR(head, last, neighbor, cost, roamingPathStamp, cursor);
        }
    } while (remaining-- > 0);
    return 0;
}
