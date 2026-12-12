#include "entity_dispatch.h"

struct Entity *spawnBurstParticle(const void *position, s32 frameSet, s32 size, s32 variant,
                                 const void *velocity, s32 soundVolume) {
    return spawnEntity(ENTITY_BURST_PARTICLE, frameSet, position, velocity, size, variant, soundVolume, 12);
}
