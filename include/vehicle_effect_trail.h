#ifndef TM3_VEHICLE_EFFECT_TRAIL_H
#define TM3_VEHICLE_EFFECT_TRAIL_H

#include "gte_vector.h"
#include "entity_spawn.h"
#include "vehicle_projectile.h"
#include "bullet_flight.h"

static inline void tickCountdown(VehicleEffect *effect) {
    if (effect->trailMode == 1)
        sampleProjectileTrail(effect);
    effect->age++;
    if (--effect->countdown == 0)
        requestEntityRemoval(effect);
}

static inline s32 advanceVehicleEffect(VehicleEffect *effect) {
    s32 active = advanceBulletFlight((BulletFlight *)effect, (struct Entity *)effect,
                                    effect->damage, effect->damage);
    s32 x = effect->current.x, y = effect->current.y, z = effect->current.z;
    effect->transform.t[0] = x;
    effect->transform.t[1] = y;
    effect->transform.t[2] = z;
    return active;
}

static inline void addSteering(EffectPosition *out, const s32 *correction) {
    s32 x = out->x;
    s32 y = out->y;
    s32 z = out->z;

    x = (u32)x + correction[0];
    y = (u32)y + correction[1];
    z = (u32)z + correction[2];
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void updateEffectFacing(VehicleEffect *effect, s32 *velocity) {
    s32 forward[3];
    gteNormalizeVec32To32(velocity, forward);
    effect->transform.m[2] = forward[0];
    effect->transform.m[5] = forward[1];
    effect->transform.m[8] = forward[2];
    if (forward[0] && forward[2]) {
        effect->transform.m[0] = forward[2];
        effect->transform.m[3] = 0;
        effect->transform.m[6] = -(u16)forward[0];
    }
    orthonormalizeRotationColumns(&effect->transform, 2, 0);
}

static inline void finishFlightFrame(VehicleEffect *effect) {
    if (effect->trailMode)
        sampleProjectileTrail(effect);
    if (++effect->age > effect->duration) {
        effect->terrainMaterial = 0;
        resolveProjectileImpact((struct Entity *)effect);
    }
}

#endif
