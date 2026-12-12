#include "gte_vector.h"
#include "scaled_position.h"
#include "ring_effect.h"
#include "impact_positions.h"
#include "contact_points.h"
#include "entity_list.h"
#include "vehicle_health.h"

/* The effect uses the low word of the product before signed division. */
static inline s32 attenuate(s32 value, s32 distance) {
    s32 product = (s32)((u32)value * distance);
    return (u32)value - product / 2048;
}

s32 applyRingContactDamage(VehicleVitals *entity, MovingAreaEffect *effect) {
    s32 impulse[3];
    TransformVector delta;
    EffectPosition targetPosition, effectPosition;
    EffectPosition *targetPoint, *effectPoint;
    TransformVector *displacement;
    TransformAxis direction;
    s32 distance, radial, lift, damage;

    if (!insertUniqueEntity(&effect->corners.contactHistory, (struct Entity *)entity)) {
        return 0;
    }
    if (effect->affectsOwner == 0 && effect->owner == (struct Entity *)entity) {
        return 0;
    }
    if (effect->hitMode == 1) {
        s32 player = entity->playerIndex;
        if (effect->playerHit[player]) {
            return 0;
        }
        effect->playerHit[player] = 1;
    }

    targetPoint = &targetPosition;
    copyPosition(targetPoint, (struct Entity *)entity);
    effectPoint = &effectPosition;
    copyPosition(effectPoint, (struct Entity *)effect);
    displacement = &delta;
    subtractPositions(displacement, targetPoint, effectPoint);
    distance = gteVecLength(&displacement->x);

    radial = attenuate(effect->radialImpulse, distance);
    gteNormalizeVec32To16(&displacement->x, &direction.x);
    gteScaleVec16To32(impulse, radial, &direction.x);

    lift = attenuate(effect->liftImpulse, distance);
    impulse[1] -= (u32)lift << 12;
    applyContactImpulse((u8 *)entity, impulse);

    damage = attenuate(effect->damage, distance);
    applyVehicleDamage(entity, (u8 *)effect->owner, damage, 0, 0);
    return 1;
}
