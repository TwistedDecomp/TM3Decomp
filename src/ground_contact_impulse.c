#include "gte_vector.h"
#include "scaled_position.h"
#include "cheat_codes.h"
#include "impact_positions.h"
#include "contact_points.h"
#include "ground_area_effect.h"
#include "vehicle_health.h"

static inline s32 impulseStrength(s32 distance) {
    return 0x1F00 / distance + 0x100;
}

static inline void quarterTurn(TransformAxis *side, const TransformAxis *direction) {
    s32 x = direction->x, y = direction->y, z = direction->z;
    side->x = -z;
    side->y = y;
    side->z = x;
}

static inline void addImpulse(s32 *total, const s32 *lateral) {
    s32 x = total[0], y = total[1], z = total[2];
    s32 dx = lateral[0], dy = lateral[1], dz = lateral[2];
    x += (u32)dx;
    y += (u32)dy;
    z += (u32)dz;
    total[0] = x;
    total[1] = y;
    total[2] = z;
}

s32 applyGroundContactImpulse(VehicleVitals *entity, GroundAreaEffect *effect) {
    s32 impulse[3];
    TransformVector delta;
    s32 lateralImpulse[3];
    EffectPosition targetPosition, effectPosition;
    TransformAxis direction, lateral;
    EffectPosition *targetPoint, *effectPoint;
    TransformVector *displacement;
    VehicleVitals *owner = (VehicleVitals *)effect->owner;
    s32 distance, strength;
    s32 *total, *cross;
    TransformAxis *side;

    if (owner == entity ||
        !insertUniqueEntity(&effect->cornerEffects.contactHistory, (struct Entity *)entity)) {
        return 0;
    }

    targetPoint = &targetPosition;
    effectPoint = &effectPosition;
    copyPosition(targetPoint, (struct Entity *)entity);
    copyPosition(effectPoint, (struct Entity *)effect);
    displacement = &delta;
    subtractPositions(displacement, effectPoint, targetPoint);
    distance = gteVecLength(&displacement->x);
    /* Clamp distance to at least one before dividing. */
    distance = 1 - ((1 - distance) & ((1 - distance) >> 31));
    if (isCheatEnabled(CHEAT_STRONG_VORTEX)) {
        strength = 4 * impulseStrength(distance);
    } else {
        strength = impulseStrength(distance);
    }
    if (entity->mode != 1 && owner->mode == 2) {
        strength -= strength / 4;
    }

    gteNormalizeVec32To16(&delta.x, &direction.x);
    gteScaleVec16To32(impulse, strength, &direction.x);
    side = &lateral;
    quarterTurn(side, &direction);
    cross = lateralImpulse;
    gteScaleVec16To32(cross, strength / 4, &side->x);
    total = impulse;
    addImpulse(total, cross);
    applyContactImpulse((u8 *)entity, total);
    return 1;
}
