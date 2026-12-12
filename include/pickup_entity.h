#ifndef TM3_PICKUP_ENTITY_H
#define TM3_PICKUP_ENTITY_H

#include "pickup.h"
#include "effect_matrix.h"
#include "terrain_geometry.h"

typedef struct {
    MapSpawn placement;
    u8 kind, respawnFactor, amount, fieldF;
    s32 entryIndex;
} PickupSpawn;

typedef struct PickupEntity {
    Pickup pickup;
    u16 angle, respawnTime;
    EffectMatrix matrix;
    TerrainModel *model;
    PickupSpawn *spawn;
} PickupEntity;

enum { PICKUP_NO_RESPAWN = 255 };

static inline s32 pickupRespawnTicks(s32 fixedSeconds) {
    s32 rounded = (s32)((u32)fixedSeconds + 0x800);
    return (u16)(rounded >> 12) * 30;
}

#endif
