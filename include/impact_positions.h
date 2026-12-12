#ifndef TM3_IMPACT_POSITIONS_H
#define TM3_IMPACT_POSITIONS_H

#include "entity_storage.h"
#include "effect_position.h"
#include "transform_basis.h"

static inline void copyPosition(EffectPosition *dest, struct Entity *entity) {
    s16 *position = entityHeaderFromPayload(entity)->position;
    s32 x = position[0], y = position[1], z = position[2];

    dest->x = x;
    dest->y = y;
    dest->z = z;
}

static inline void subtractPositions(TransformVector *out, const EffectPosition *first,
                                     const EffectPosition *second) {
    s32 x = first->x, y = first->y, z = first->z;
    s32 otherX = second->x, otherY = second->y, otherZ = second->z;

    x -= otherX;
    y -= otherY;
    z -= otherZ;
    out->x = x;
    out->y = y;
    out->z = z;
}

#endif
