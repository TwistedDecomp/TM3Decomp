#ifndef TM3_GROUND_EFFECT_PLACEMENT_H
#define TM3_GROUND_EFFECT_PLACEMENT_H

#include "map_collision.h"
#include "ground_area_effect.h"
#include "identity_rotation.h"

/* Shared mixed-source placement used by the two ground-effect initializers. */
static inline void placeGroundEffect(EffectMatrix *matrix, EntityHeader *header,
                                     const EffectPosition *origin) {
    Matrix *transform = &matrix->transform;
    s16 *world;
    s32 x, y, z;

    SET_IDENTITY_ROTATION(matrix);
    transform->t[0] = origin->x;
    transform->t[1] = traceMapGroundHeight(origin->x, origin->y, origin->z);
    transform->t[2] = origin->z;

    world = header->position;
    x = transform->t[0];
    y = transform->t[1];
    z = transform->t[2];
    world[0] = x;
    world[1] = y;
    world[2] = z;
}

#endif
