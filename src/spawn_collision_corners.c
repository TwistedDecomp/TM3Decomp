#include "entity_dispatch.h"
#include "effect_spawn_callbacks.h"

s32 spawnCollisionCorners(CollisionCornerGroup *group, EffectPosition *origin, struct Entity *owner) {
    EffectPosition corner;
    s32 radius;
    s32 *radiusPtr = &radius;
    s32 complete;
    s32 kind = ENTITY_COLLISION_CORNER;
    s32 i;

    group->contactHistory = 0;

    corner.x = origin->x + 0x400;
    corner.y = origin->y;
    corner.z = origin->z + 0x400;
    *radiusPtr = 0xB85;
    group->corners[0] = spawnEntity(kind, &corner, radiusPtr, owner);
    complete = (group->corners[0] != 0);

    corner.x = origin->x + 0x400;
    corner.y = origin->y;
    corner.z = origin->z - 0x400;
    group->corners[1] = spawnEntity(kind, &corner, radiusPtr, owner);
    if (group->corners[1] == 0) {
        complete = 0;
    }

    corner.x = origin->x - 0x400;
    corner.y = origin->y;
    corner.z = origin->z - 0x400;
    group->corners[2] = spawnEntity(kind, &corner, radiusPtr, owner);
    if (group->corners[2] == 0) {
        complete = 0;
    }

    corner.x = origin->x - 0x400;
    corner.y = origin->y;
    corner.z = origin->z + 0x400;
    group->corners[3] = spawnEntity(kind, &corner, radiusPtr, owner);
    if (group->corners[3] == 0) {
        complete = 0;
    }

    if (complete == 0) {
        for (i = 0; i < COLLISION_CORNER_COUNT; i++) {
            if (group->corners[i]) {
                requestEntityRemoval(group->corners[i]);
            }
        }
    }
    return complete;
}
