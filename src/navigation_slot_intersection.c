#include "navigation_map.h"
#include "gte_macros.h"

s32 intersectNavigationSlot(NavigationSlot *slot, NavigationQuery *query) {
    s32 firstX = query->region->points[slot->firstPoint].x;
    s32 lastX = query->region->points[slot->lastPoint].x;
    s32 startX = query->start.x;
    s32 endX = query->endX;
    s32 dx0 = endX - startX;
    s32 low, high;
    s32 dx1;
    s32 firstZ, lastZ, startZ, endZ, dz0, dz1;
    s32 numerator, otherNumerator, determinant;

    if (dx0 <= 0) {
        low = endX;
        high = startX;
    } else {
        low = startX;
        high = endX;
    }
    dx1 = lastX - firstX;
    if (dx1 <= 0) {
        if (high < lastX || firstX < low)
            return 0;
    } else {
        if (high < firstX || lastX < low)
            return 0;
    }

    firstZ = query->region->points[slot->firstPoint].z;
    lastZ = query->region->points[slot->lastPoint].z;
    startZ = query->start.z;
    endZ = query->endZ;
    dz0 = endZ - startZ;
    if (dz0 <= 0) {
        low = endZ;
        high = startZ;
    } else {
        low = startZ;
        high = endZ;
    }
    dz1 = lastZ - firstZ;
    if (dz1 <= 0) {
        if (high < lastZ || firstZ < low)
            return 0;
    } else {
        if (high < firstZ || lastZ < low)
            return 0;
    }

    gte_ldR11R12(dx0);
    gte_ldR22R23(dx1);
    gte_ldR33(startX - firstX);
    gte_ldir1(dz0);
    gte_ldir2(dz1);
    gte_ldir3(startZ - firstZ);
    gte_op0();
    gte_stlvnl1(otherNumerator);
    gte_stlvnl2(determinant);
    gte_stlvnl0(numerator);

    if (determinant < 0 || (otherNumerator = -otherNumerator) < 0 ||
        otherNumerator > determinant || numerator < 0 ||
        numerator > determinant || determinant == 0) {
        return 0;
    }
    if (query->intersection) {
        /* The product wraps before the signed division on long probes. */
        query->intersection[0] = startX + (s32)((u32)numerator * query->dx) / determinant;
        query->intersection[1] = startZ + (s32)((u32)numerator * query->dz) / determinant;
    }
    return 1;
}
