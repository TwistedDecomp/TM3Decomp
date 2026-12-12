#include "psyq_matrix.h"
#include "segment_intersection.h"
#include "gte_square.h"

/* PsyQ LIBGTE OuterProduct0 */

s32 intersectSegmentsXZ(const TransformVector *p0, const TransformVector *p1,
                        const TransformVector *q0, const TransformVector *q1,
                        s32 *pNumerator, s32 *qNumerator, s32 *denominator) {
    GteVector xAxis, zAxis, cross;
    s32 p, q, det;
    GteVector *xCoefficients, *zCoefficients;
    s32 pStartX, pEndX, qStartX, qEndX, pDeltaX, qDeltaX;
    s32 pStartZ, pEndZ, qStartZ, qEndZ, pDeltaZ, qDeltaZ;
    s32 low, high;

    /* Test each projected interval before forming the cross product. */
    pStartX = p0->x;
    pEndX = p1->x;
    qStartX = q0->x;
    qEndX = q1->x;
    pDeltaX = (u32)pEndX - pStartX;
    if (pDeltaX <= 0) {
        low = pEndX;
        high = pStartX;
    } else {
        low = pStartX;
        high = pEndX;
    }
    qDeltaX = (u32)qEndX - qStartX;
    if (qDeltaX <= 0) {
        if (high < qEndX || qStartX < low) {
            return 0;
        }
    } else if (high < qStartX || qEndX < low) {
        return 0;
    }

    pStartZ = p0->z;
    pEndZ = p1->z;
    qStartZ = q0->z;
    qEndZ = q1->z;
    pDeltaZ = (u32)pEndZ - pStartZ;
    if (pDeltaZ <= 0) {
        low = pEndZ;
        high = pStartZ;
    } else {
        low = pStartZ;
        high = pEndZ;
    }
    qDeltaZ = (u32)qEndZ - qStartZ;
    if (qDeltaZ <= 0) {
        if (high < qEndZ || qStartZ < low) {
            return 0;
        }
    } else if (high < qStartZ || qEndZ < low) {
        return 0;
    }

    xCoefficients = &xAxis;
    xCoefficients->component[0] = pDeltaX;
    xCoefficients->component[1] = qDeltaX;
    xCoefficients->component[2] = (u32)pStartX - qStartX;
    zCoefficients = &zAxis;
    zCoefficients->component[0] = pDeltaZ;
    zCoefficients->component[1] = qDeltaZ;
    zCoefficients->component[2] = (u32)pStartZ - qStartZ;
    OuterProduct0(xCoefficients, zCoefficients, &cross);

    p = cross.component[0];
    q = 0u - cross.component[1];
    det = cross.component[2];
    if (det >= 0) {
        if (q < 0 || q > det || p < 0 || p > det) {
            return 0;
        }
    } else if (q > 0 || q < det || p > 0 || p < det) {
        return 0;
    }
    if (det == 0) {
        return 2;
    }
    *pNumerator = p;
    *qNumerator = q;
    *denominator = det;
    return 1;
}
