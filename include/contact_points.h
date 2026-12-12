#ifndef TM3_CONTACT_POINTS_H
#define TM3_CONTACT_POINTS_H

#include "model_parts.h"

typedef struct {
    s32 mass;
    ModelVertex previousPosition;
    ModelVertex transformed;
    s32 fixed[3];
    s32 velocity[3];
    s32 acceleration[3];
    s32 springForce[3];
    s32 impulse[3];
    struct VehicleWheel *wheel;
    s16 direction[3];
    u8 fields5a[2];
    s16 hasContact;
    u8 field5E;
    u8 surface;
    s32 tangentSpeed;
    s32 gravityForce;
    s32 accelerationScale;
    s32 inverseAccelerationScaleQ12;
} ContactPoint;

void resolveContactPointCollision(ContactPoint *point);
void applyContactFriction(ContactPoint *point, s16 *axis, s32 load, s32 staticLimit, s32 slidingLimit);
void advanceContactPoint(ContactPoint *point);
void applyContactImpulse(u8 *entity, s32 *delta);

#endif
