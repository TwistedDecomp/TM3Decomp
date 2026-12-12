#include "navigation_map.h"

extern const u8 navigationChildOrder[4][4];

enum { SEGMENT_END = 4096 };

/* Clip the Q12 interval [low, high] to a cell boundary. An entering crossing
   raises low. A leaving crossing can shorten the interval at its upper limit. */
#define CLIP_CELL_PLANE(planeDistance, component, upperLimit, low, high, inside)                   \
    {                                                                                              \
        s32 direction = (component);                                                               \
        s32 distance = (planeDistance);                                                            \
        s32 fraction;                                                                              \
        inside = 1;                                                                                \
        if (direction < 0) {                                                                       \
            fraction = (s32)((u32)distance << 12) / direction;                                     \
            if (fraction < low)                                                                    \
                inside = 0;                                                                        \
            else if (fraction < (upperLimit))                                                      \
                high = fraction;                                                                   \
        } else if (direction > 0) {                                                                \
            fraction = (s32)((u32)distance << 12) / direction;                                     \
            if (fraction > high)                                                                   \
                inside = 0;                                                                        \
            else if (fraction > low)                                                               \
                low = fraction;                                                                    \
        } else if (distance > 0) {                                                                 \
            inside = 0;                                                                            \
        }                                                                                          \
    }

NavigationSlot *findNavigationSegmentHit(NavigationCell *cell, NavigationCell *previous,
                              NavigationQuery *query) {
    NavigationSlot *hit = 0;
    s32 i;

    if (cell->hasChildren) {
        const u8 (*childOrder)[4];
        s32 fullRangeEnd;
        i = 0;
        childOrder = navigationChildOrder;
        fullRangeEnd = SEGMENT_END;
        do {
            u32 visit = (u32)i + (u32)query->direction * 4;
            u8 quadrant = *(const u8 *)(visit + (u32)childOrder);
            s32 index = cell->children[quadrant];
            NavigationCell *child = &query->region->cells[index];
            if (child != previous) {
                s32 low = 0, high = fullRangeEnd, inside;
                s32 size = 0x10000 >> child->shift;
                /* The first plane sees the entire segment. Each later plane
                   receives the upper limit left by the preceding plane. */
                CLIP_CELL_PLANE(child->x - query->start.x, query->dx, SEGMENT_END, low, high,
                                inside);
                if (!inside)
                    continue;
                CLIP_CELL_PLANE(query->start.x - (child->x + size), (s32)(0u - query->dx), high,
                                low, high, inside);
                if (!inside)
                    continue;
                CLIP_CELL_PLANE(child->z - query->start.z, query->dz, high, low, high, inside);
                if (!inside)
                    continue;
                CLIP_CELL_PLANE(query->start.z - (child->z + size), (s32)(0u - query->dz), high,
                                low, high, inside);
                if (!inside)
                    continue;
                hit = findNavigationSegmentHit(child, 0, query);
                if (hit)
                    break;
            }
        } while (++i < 4);
    } else {
        for (i = cell->slotCount - 1; i >= 0; i--) {
            hit = &query->region->slots[cell->slotIndices[i]];
            if (hit->enabled && intersectNavigationSlot(hit, query))
                break;
            hit = 0;
        }
    }
    if (hit)
        return hit;
    /* A nonnull previous cell permits ascent and excludes the branch just visited. */
    if (cell->parent >= 0 && previous)
        return findNavigationSegmentHit(&query->region->cells[cell->parent], cell, query);
    return 0;
}
