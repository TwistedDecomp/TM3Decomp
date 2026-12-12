#include "segment_intersection.h"

s32 intersectSegmentsExcludingSecondEnd(const TransformVector *p0, const TransformVector *p1,
                  const TransformVector *q0, const TransformVector *q1) {
    s32 p, q, denominator;

    if (intersectSegmentsXZ(p0, p1, q0, q1, &p, &q, &denominator) != 1) {
        return 0;
    }
    if (denominator > 0 && q >= denominator) {
        return 0;
    }
    if (denominator < 0 && q <= denominator) {
        return 0;
    }
    return denominator;
}
