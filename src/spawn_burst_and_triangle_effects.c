#include "entity_spawn.h"
#include "effect_position.h"

extern EffectOffset entityEffectOffset[];

void spawnBurstAndTriangleEffects(s16 *position) {
    s32 triangleSize;
    s32 triangleColor;
    EffectOffset offset;
    EffectPosition *velocity = &offset.position;

    triangleSize = 0x20;
    triangleColor = 0x24;
    offset = entityEffectOffset[0];
    spawnBurstParticle(position, 0, 0x4B0, 0, velocity, BURST_DEFAULT_VOLUME);
    offset.position.x = 0;
    velocity->y = 0;
    velocity->z = 0;
    spawnBurstParticle(position, 1, 0x4B0, 0, velocity, BURST_DEFAULT_VOLUME);
    spawnEntity(ENTITY_PARTICLE_TRIANGLES, position, &triangleSize, &triangleColor);
}
