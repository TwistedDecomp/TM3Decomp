#include "entity_spawn.h"
#include "burst_particle.h"

void updateBurstParticle(BurstParticle *effect) {
    EffectPosition *position;

    if ((u32)effect->ticks >= (u32)effect->ticksPerFrame) {
        if (++effect->color.channels.frame >= effect->sequence->count) {
            requestEntityRemoval(effect);
        }
        effect->ticks = 0;
    }

    effect->ticks++;
    position = &effect->position;
    {
        s32 x = position->x;
        s32 y = position->y;
        s32 z = position->z;

        x += effect->velocity.x;
        y += effect->velocity.y;
        z += effect->velocity.z;
        setEffectPosition(position, x, y, z);
    }
}
