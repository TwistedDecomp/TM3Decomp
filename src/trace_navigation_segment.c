#include "navigation_map.h"

NavigationSlot *traceNavigationSegment(NavigationRegion *region, NavigationCell *cell,
                              const s16 *start, const s16 *delta, s16 *intersection) {
    NavigationQuery query;

    query.region = region;
    query.start = *(const NavigationPoint *)start;
    query.endX = start[0] + delta[0];
    query.endZ = start[1] + delta[1];
    query.dx = delta[0];
    query.dz = delta[1];
    query.intersection = intersection;
    if (query.dz < 0)
        query.direction = 2;
    else
        query.direction = 0;
    if (query.dx >= 0)
        query.direction |= 1;
    return findNavigationSegmentHit(cell, (NavigationCell *)999, &query);
}
