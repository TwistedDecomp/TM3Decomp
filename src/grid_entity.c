#include "game_random.h"
#include "grid_entity.h"
#include "impact_positions.h"

GridEntity *radarGridEntity = 0;

void destroyGridEntity(GridEntity *grid) {
    EntityHeader *header = entityHeaderFromPayload(grid);
    EffectPosition origin, position;
    s32 i = 0;
    EffectPosition *out = &position;
    s32 range, upper, delay = i;

    copyPosition(&origin, (struct Entity *)grid);
    {
        s32 minimum = 1;
        s32 doubled = (u32)header->collisionRadius * 2;
        s32 difference = (u32)minimum - doubled;
        /* Apply the minimum using the sign of the wrapping difference. */
        range = (u32)minimum - (difference & (difference >> 31));
    }
    upper = range + (u32)(range / 2);
    for (; i < 8; delay += 15, ++i) {
        s32 offset = 512 - nextGameRandom() % 1024;
        s32 value = (u32)upper - nextGameRandom() % range;
        s32 x = origin.x;
        s32 y = origin.y;
        s32 z = origin.z;
        s32 shiftedX = x + offset;
        s32 shiftedY = y + offset;
        s32 shiftedZ = z + offset;

        position.x = shiftedX;
        out->y = shiftedY;
        out->z = shiftedZ;
        spawnEntity(ENTITY_DELAYED_CALLBACK, delay, spawnGridDestructionBurst, 5,
                      (s16)shiftedX, position.y, position.z, 0, value);
    }
    if (grid->config->mode == 1)
        radarGridEntity = 0;
}

GridEntity *getRadarGridEntity(void) {
    return radarGridEntity;
}

