#ifndef TM3_SEGMENT_INTERSECTION_H
#define TM3_SEGMENT_INTERSECTION_H

#include "transform_basis.h"

/* Returns 0 for rejection, 1 with fractions, or 2 for a degenerate cross product. */
s32 intersectSegmentsXZ(const TransformVector *p0, const TransformVector *p1,
                        const TransformVector *q0, const TransformVector *q1,
                        s32 *pNumerator, s32 *qNumerator, s32 *denominator);

#endif
