#include "effect_model.h"
#include "entity_spawn.h"


typedef struct {
    s16 position[3];
    s32 triangleSize;
    s32 triangleColor;
    s32 color;
} EffectParameters;

void spawnGridDestructionBurst(s16 x, s16 y, s16 z, s32 kind, s32 value) {
    EffectParameters storage;
    s16 *position = storage.position;

    position[0] = x;
    position[1] = y;
    storage.triangleSize = 0x40;
    storage.triangleColor = 0x24;
    storage.color = 0x202020;
    position[2] = z;

    spawnBurstParticle(position, kind, value, 0, 0, BURST_DEFAULT_VOLUME);
    spawnEntity(ENTITY_PARTICLE_TRIANGLES, position, &storage.triangleSize, &storage.triangleColor);
    spawnEntity(ENTITY_MOVING_RING, position, &storage.color, 0x50, 0x555, 0x180, 0x14,
                  0, 0, 0, terrainRenderData->sets[5].frames[0].texture, 1, 0x800, 0x800, 1);
}
