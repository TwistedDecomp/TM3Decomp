#include "rounded_multiply.h"
#include "vehicle_health.h"
#include "vector_projection.h"

/* Snapshot all three components before writing an output vector. */
#define DIFFERENCE(dest, right, left) { \
    const s32 *rhs = (right); \
    const s32 *lhs = (left); \
    s32 *out = (dest); \
    s32 x = (right)[0], y = rhs[1], z = rhs[2]; \
    s32 lx = (left)[0], ly = lhs[1], lz = lhs[2]; \
    x = (u32)x - lx; \
    y = (u32)y - ly; \
    z = (u32)z - lz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define APPLY_FORCE(dest, op, force) { \
    s32 *out = (dest); \
    s32 x = (dest)[0], y = out[1], z = out[2]; \
    const s32 *delta = (force); \
    s32 fx = (force)[0], fy = delta[1], fz = delta[2]; \
    x = (u32)x op fx; \
    y = (u32)y op fy; \
    z = (u32)z op fz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

void applyVehicleContactSprings(VehicleVitals *vehicle) {
    s32 relativeVelocity[3], force[3], separation[3];
    s16 up[4];
    s32 perpendicular[3];
    VehicleContactPair *pair;

    pair = vehicle->pairs;
    if (pair >= vehicle->pairsEnd)
        return;
    do {
        ContactPoint *first = pair->first;
        ContactPoint *second = pair->second;
        s32 length, damping, extension;

        DIFFERENCE(separation, second->fixed, first->fixed);
        DIFFERENCE(relativeVelocity, second->velocity, first->velocity);
        /* A free spring acts along the line joining its endpoints. */
        if (!pair->useVehicleUp) {
            length = normalizeVec32To16(separation, &pair->direction.x);
            extension = (u32)length - pair->restLength;
            damping = dotVec32By16(relativeVelocity, &pair->direction.x);
            damping = multiplyShiftRounded(0x200, damping, 12);
            scaleVec16To32(force, &pair->direction.x, 0u - ((u32)extension * 8 + damping), 12);
        } else {
            /* Resolve suspension along the vehicle up axis and in its perpendicular plane. */
            normalizeVec32To16(separation, &pair->direction.x);
            {
                s16 *out = up;
                s32 x = vehicle->transform.m[1];
                s32 y = vehicle->transform.m[4];
                s32 z = vehicle->transform.m[7];
                up[0] = x;
                out[1] = y;
                out[2] = z;
            }
            extension = (u32)dotVec32By16(separation, up) - pair->restLength;
            damping = dotVec32By16(relativeVelocity, up);
            damping = multiplyShiftRounded(0x400, damping, 12);
            scaleVec16To32(force, up, 0u - ((u32)extension * 8 + damping), 12);

            removeVectorProjection32(separation, up, perpendicular);
            removeVectorProjection32(relativeVelocity, up, relativeVelocity);
            length = normalizeVec32To16(perpendicular, up);
            addScaledVec16To32(force, up, 0u - (u32)length * 8, 12);
            length = normalizeVec32To16(relativeVelocity, up);
            damping = multiplyShiftRounded(0x200, length, 12);
            addScaledVec16To32(force, up, 0u - (u32)damping, 12);
        }

        APPLY_FORCE(first->acceleration, -, force);
        APPLY_FORCE(first->springForce, -, force);
        APPLY_FORCE(second->acceleration, +, force);
        APPLY_FORCE(second->springForce, +, force);
    } while (++pair < vehicle->pairsEnd);
}
