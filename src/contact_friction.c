#include "rounded_multiply.h"
#include "contact_points.h"
#include "vector_projection.h"

static inline void subtractVector(s32 *out, const s32 *delta) {
    s32 x = out[0], y = out[1], z = out[2];
    s32 dx = delta[0], dy = delta[1], dz = delta[2];
    x = (u32)x - dx;
    y = (u32)y - dy;
    z = (u32)z - dz;
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

void applyContactFriction(ContactPoint *point, s16 *axis, s32 load, s32 staticLimit, s32 slidingLimit) {
    s32 tangentAcceleration[3];
    s32 tangentVelocity[3];
    s16 accelerationDirection[3];
    s16 velocityDirection[3];

    removeVectorProjection32(point->velocity, axis, tangentVelocity);
    removeVectorProjection32(point->acceleration, axis, tangentAcceleration);
    point->tangentSpeed = vec32Length(tangentVelocity);
    if (tangentVelocity[0] == 0 && tangentVelocity[1] == 0 && tangentVelocity[2] == 0) {
        s32 magnitude = vec32Length(tangentAcceleration);
        staticLimit = (u32)staticLimit * load;
        if (staticLimit >= magnitude) {
            subtractVector(point->acceleration, tangentAcceleration);
        } else {
            staticLimit = (0u - slidingLimit) * load;
            normalizeVec32To16(tangentAcceleration, accelerationDirection);
            addScaledVec16To32(point->acceleration, accelerationDirection, staticLimit, 12);
        }
    } else {
        s32 magnitude;
        addScaledVec32To32(tangentVelocity, tangentAcceleration, point->accelerationScale, 18);
        magnitude = vec32Length(tangentVelocity);
        slidingLimit = (u32)slidingLimit * load;
        if (multiplyShiftRounded(slidingLimit, point->accelerationScale, 18) >= magnitude) {
            addScaledVec32To32(point->acceleration, tangentVelocity, 0u - point->inverseAccelerationScaleQ12, 12);
        } else {
            normalizeVec32To16(tangentVelocity, velocityDirection);
            addScaledVec16To32(point->acceleration, velocityDirection, 0u - slidingLimit, 12);
        }
    }
}
