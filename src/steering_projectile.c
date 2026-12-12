#include "gte_vector.h"
#include "vehicle_effect_trail.h"
#include "owner_effect_transform.h"

void updateSteeringProjectile(VehicleEffect *effect) {
    EffectPosition direction, axis;
    s32 x, z;
    s32 horizontal[3], correction[3], velocity[3];
    s32 *adjustment, *flat, *motion;

    if (effect->countdown) {
        tickCountdown(effect);
        return;
    }
    if (!advanceVehicleEffect(effect)) {
        resolveProjectileImpact((struct Entity *)effect);
        return;
    }
    flat = horizontal;
    x = effect->transform.m[2];
    z = effect->transform.m[8];
    horizontal[0] = x;
    flat[1] = 0;
    flat[2] = z;
    gteNormalizeVec16To16(&effect->direction.x, &direction.x);
    gteNormalizeVec32To16(flat, &axis.x);
    adjustment = correction;
    gteScaleVec16To32Q12(adjustment, 0x300, &axis.x);
    addSteering(&direction, adjustment);
    gteNormalizeVec16To16(&direction.x, &direction.x);
    motion = velocity;
    gteScaleVec16To32Q12(motion, effect->speed, &direction.x);
    setEffectPosition(&effect->direction, motion[0], motion[1], motion[2]);
    updateEffectFacing(effect, motion);
    finishFlightFrame(effect);
}
