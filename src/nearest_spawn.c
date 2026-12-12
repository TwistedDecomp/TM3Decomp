#include "octagonal_distance.h"
#include "tile_map.h"

EffectPosition fallbackSpawnPosition = {0, -2000, 0};

static inline void copyPoint(TransformVector *out, const EffectPosition *point) {
    s32 x = point->x, y = point->y, z = point->z;
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void subtractPoint(TransformVector *out, const TransformVector *position,
                                 const EffectPosition *point) {
    u32 x = position->x, y = position->y, z = position->z;
    s32 px = point->x, py = point->y, pz = point->z;
    x -= px;
    y -= py;
    z -= pz;
    out->x = x;
    out->y = y;
    out->z = z;
}

void findNearestType1Spawn(TransformVector *out, const TransformVector *reference) {
    TransformVector delta;
    s32 bestDistance;
    s32 index;

    bestDistance = 0x7fffffff;
    index = 0;
    {
        const EffectPosition *start = &fallbackSpawnPosition;
        s32 x = fallbackSpawnPosition.x, y = start->y, z = start->z;
        out->x = x;
        out->y = y;
        out->z = z;
    }
    /* Type 1 points can follow gaps. Scan every slot and keep the first tie. */
    for (; index < 128; index++) {
        TileMap *map = activeTileMap;
        MapSpawnPoint *entry;
        if (map->spawnPoints[index].kind == 1) {
            s32 distance;
            entry = &map->spawnPoints[index];
            subtractPoint(&delta, reference, &entry->position);
            distance = approximateDistance3D(delta.x, delta.y, delta.z);
            if (distance < bestDistance) {
                MapSpawnPoint *selected = &activeTileMap->spawnPoints[index];
                bestDistance = distance;
                copyPoint(out, &selected->position);
            }
        }
    }
}
