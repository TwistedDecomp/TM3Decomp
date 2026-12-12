#ifndef TM3_NAVIGATION_SEARCH_H
#define TM3_NAVIGATION_SEARCH_H

#include "navigation_map.h"

enum {
    NAV_SEARCH_OPEN = 1,
    NAV_SEARCH_CLOSED = 2,
    NAV_SEARCH_VISIT_LIMIT = 5000
};

#define SEARCH_NODE(index) (navigationMap.nodes[(index)])

/*
 * Plain compound statement rather than do { ... } while (0): PsyQ GCC 2.8.1
 * emits loop notes around do-while(0), changing register-allocation weights.
 */
#define QUEUE_NAVIGATION_NEIGHBOR(headVar, parentNode, neighborNode, newCost, stampVal, cursorVar) \
    { \
        if (SEARCH_NODE(neighborNode).stamp == (stampVal)) { \
            if (SEARCH_NODE(neighborNode).searchState == NAV_SEARCH_OPEN) { \
                s16 before, after; \
                if ((newCost) >= SEARCH_NODE(neighborNode).cost) { \
                    continue; \
                } \
                SEARCH_NODE(neighborNode).parent = (parentNode); \
                SEARCH_NODE(neighborNode).cost = (newCost); \
                SEARCH_NODE(neighborNode).depth = SEARCH_NODE(parentNode).depth + 1; \
                before = SEARCH_NODE(neighborNode).previous; \
                if (before >= 0) { \
                    SEARCH_NODE(before).next = SEARCH_NODE(neighborNode).next; \
                } else { \
                    /* Retail clears the list when the improved node was its head. */ \
                    (headVar) = -1; \
                } \
                after = SEARCH_NODE(neighborNode).next; \
                if (after >= 0) { \
                    SEARCH_NODE(after).previous = SEARCH_NODE(neighborNode).previous; \
                } \
            } else if (SEARCH_NODE(neighborNode).searchState == NAV_SEARCH_CLOSED) { \
                continue; \
            } \
        } else { \
            SEARCH_NODE(neighborNode).stamp = (stampVal); \
            SEARCH_NODE(neighborNode).cost = (newCost); \
            SEARCH_NODE(neighborNode).parent = (parentNode); \
            SEARCH_NODE(neighborNode).depth = SEARCH_NODE(parentNode).depth + 1; \
            SEARCH_NODE(neighborNode).searchState = NAV_SEARCH_OPEN; \
        } \
        if ((headVar) < 0) { \
            SEARCH_NODE(neighborNode).next = -1; \
            SEARCH_NODE(neighborNode).previous = -1; \
            (headVar) = (neighborNode); \
        } else { \
            (cursorVar) = (headVar); \
            { \
                s16 before = -1; \
                while ((cursorVar) >= 0 && SEARCH_NODE(cursorVar).cost < SEARCH_NODE(neighborNode).cost) { \
                    before = (cursorVar); \
                    (cursorVar) = SEARCH_NODE(cursorVar).next; \
                } \
                if (before >= 0) { \
                    SEARCH_NODE(neighborNode).next = SEARCH_NODE(before).next; \
                    (cursorVar) = SEARCH_NODE(neighborNode).next; \
                    if ((cursorVar) >= 0) { \
                        SEARCH_NODE(cursorVar).previous = (neighborNode); \
                    } \
                    SEARCH_NODE(before).next = (neighborNode); \
                    SEARCH_NODE(neighborNode).previous = before; \
                } else { \
                    SEARCH_NODE(neighborNode).next = (headVar); \
                    SEARCH_NODE(neighborNode).previous = -1; \
                    SEARCH_NODE(headVar).previous = (neighborNode); \
                    (headVar) = (neighborNode); \
                } \
            } \
        } \
    }

#endif
