#ifndef TM3_MAP_SPRITE_SPAWN_H
#define TM3_MAP_SPRITE_SPAWN_H

#include "entity_storage.h"
#include "map_effect.h"

static inline MapEffectEntry *spriteEffectEntry(u8 variant) {
    u32 offset = variant * sizeof(MapEffectEntry);
    return (MapEffectEntry *)(offset + (u32)mapMaterials);
}

/*
 * Copy the spawn position into the entity header. The sprite initializers end
 * with this and have no return statement, so the dispatcher's success test
 * reads whatever is left in the return register: this header address.
 */
static inline void setMapSpriteWorldPosition(void *payload, const s32 *position) {
    s16 *world = entityHeaderFromPayload(payload)->position;
    s32 x = position[0], y = position[1], z = position[2];

    world[0] = x;
    world[1] = y;
    world[2] = z;
}

#endif
