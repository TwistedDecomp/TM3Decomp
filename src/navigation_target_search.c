#include "navigation_search.h"

u16 targetPathStamp = 0;

s32 findTargetNavigationPath(s16 *path, s16 start, s16 target) {
    s16 head, last;
    s16 cursor;
    s32 remaining;
    u16 nextStamp;

    if (!SEARCH_NODE(target).enabled || !SEARCH_NODE(start).enabled) {
        return 0;
    }
    nextStamp = targetPathStamp + 1;
    SEARCH_NODE(start).cost = 0;
    targetPathStamp = nextStamp;
    SEARCH_NODE(start).depth = 0;
    SEARCH_NODE(start).stamp = targetPathStamp;
    SEARCH_NODE(start).searchState = NAV_SEARCH_OPEN;
    SEARCH_NODE(start).parent = -1;
    SEARCH_NODE(start).previous = -1;
    SEARCH_NODE(start).next = -1;

    head = start;
    remaining = NAV_SEARCH_VISIT_LIMIT - 1;
    do {
        s32 i;
        if (head < 0) {
            return 0;
        }
        last = head;
        head = SEARCH_NODE(last).next;
        if (head >= 0) {
            SEARCH_NODE(head).previous = -1;
        }
        SEARCH_NODE(last).searchState = NAV_SEARCH_CLOSED;
        if (last == target) {
            s32 count = SEARCH_NODE(last).depth + 1;
            /* The count is capped even when the parent chain continues. */
            if (count > NAV_PATH_CAPACITY) {
                count = NAV_PATH_CAPACITY;
            }
            cursor = last;
            for (i = count - 1; cursor >= 0; --i) {
                path[i] = cursor;
                cursor = SEARCH_NODE(cursor).parent;
            }
            return count;
        }
        for (i = SEARCH_NODE(last).edgeCount - 1; i >= 0; --i) {
            s16 neighbor = SEARCH_NODE(last).edges[i].neighbor;
            u16 cost;
            if (!SEARCH_NODE(neighbor).enabled) {
                continue;
            }
            cost = SEARCH_NODE(last).cost + SEARCH_NODE(last).edges[i].cost;
            QUEUE_NAVIGATION_NEIGHBOR(head, last, neighbor, cost, targetPathStamp, cursor);
        }
    } while (remaining-- > 0);
    return 0;
}
