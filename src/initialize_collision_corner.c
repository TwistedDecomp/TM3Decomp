#include "entity_spawn_args.h"
#include "entity_storage.h"
#include "effect_position.h"
#include "entity_list.h"

s32 initializeCollisionCorner(struct Entity *entity, void *arguments) {
    const EffectPosition *position;
    const s32 *radius;
    struct Entity *owner;
    s32 x, y, z;
    s16 *world;

    position = NEXT_SPAWN_ARG(arguments, const EffectPosition *);
    radius = NEXT_SPAWN_ARG(arguments, const s32 *);
    owner = NEXT_SPAWN_ARG(arguments, struct Entity *);
    x = position->x;
    y = position->y;
    z = position->z;
    world = entityHeaderFromPayload(entity)->position;
    entityHeaderFromPayload(entity)->position[0] = x;
    world[1] = y;
    world[2] = z;
    entityHeaderFromPayload(entity)->collisionRadius = *radius;
    ((CollisionCorner *)entity)->owner = owner;
    return 1;
}
