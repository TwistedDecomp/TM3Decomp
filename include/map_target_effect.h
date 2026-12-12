#ifndef TM3_MAP_TARGET_EFFECT_H
#define TM3_MAP_TARGET_EFFECT_H

#include "gte_vector.h"
#include "tile_map.h"

extern s32 mapStripDurationQ12, mapStripSpeed, mapStripImpactImpulse, mapStripDamage;

enum { MAP_TARGET_LIGHTNING = 3, MAP_TARGET_SPACESHIP = 5 };

#define MAP_POINT_OFFSET(field) ((unsigned long)&((TileMap *)0)->spawnPoints[0].field)

/* Each spawn occupies eight bytes. Index 128 probes the following reserved bytes. */
#define MAP_TARGET_KIND(map, index) (((const u8 *)(map) + ((index) << 3))[MAP_POINT_OFFSET(kind)])

static inline s32 scanMapTargets(const TileMap *map) {
    s32 index = 0;
    while (MAP_TARGET_KIND(map, index) && MAP_TARGET_KIND(map, index) != 2 && index < 128)
        ++index;
    return index;
}

static inline void buildTargetOrientation(Matrix *transform, const EffectPosition *direction) {
    transform->m[2] = direction->x;
    transform->m[5] = direction->y;
    transform->m[8] = direction->z;
    transform->m[0] = direction->z;
    transform->m[3] = 0;
    transform->m[6] = -direction->x;
}

static inline struct Entity *launchMapStrip(void *owner, EffectPosition *position, Matrix *transform) {
    s32 lifetime = ((u32)mapStripDurationQ12 * 30 + 0x800) >> 12;
    return spawnEntity(ENTITY_MAP_STRIP, owner, transform, position, mapStripSpeed,
                         lifetime, mapStripDamage, mapStripImpactImpulse);
}

#endif
