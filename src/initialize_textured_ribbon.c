#include "entity_spawn_args.h"
#include "ribbon_effect.h"
#include "entity_storage.h"

s32 initializeTexturedRibbon(RibbonEffect *effect, void *arguments) {
    const s16 *source;
    EffectPosition *out;
    u8 *owner;
    s32 x, y, z;
    effect->owner = NEXT_SPAWN_ARG(arguments, struct Entity *);
    effect->target = NEXT_SPAWN_ARG(arguments, struct Entity *);
    owner = (u8 *)effect->owner;
    source = entityHeaderFromPayload(owner)->position;
    x = entityHeaderFromPayload(owner)->position[0];
    y = source[1];
    z = source[2];
    out = &effect->start;
    effect->start.x = x;
    out->y = y;
    out->z = z;
    effect->age = 0;
    effect->contactDamage = NEXT_SPAWN_ARG(arguments, u16);
    entityHeaderFromPayload(effect)->collisionRadius = 128;
    updateRibbonPath(effect);
    return 1;
}
