#include "entity_storage.h"
#include "burst_particle.h"
#include "tracked_sound.h"
#include "entity_dispatch.h"

enum { BURST_SOUND_FLAGS = SOUND_WITH_POSITION | SOUND_WITH_PITCH | SOUND_VARY_PITCH };

TerrainSpriteFrames *terrainSpriteFrames = 0;

static inline s32 maximum(s32 a, s32 b) {
    s32 difference = (u32)a - b;
    return (u32)a - (difference & (difference >> 31));
}

static inline s32 minimum(s32 a, s32 b) {
    s32 difference = (u32)a - b;
    return (u32)(difference & (difference >> 31)) + b;
}

typedef struct {
    const EffectPosition *origin, *velocity;
    s32 size, variant, soundVolume, duration;
} BurstSpawnTail;

s32 initializeBurstParticle(struct Entity *entity, void *arguments) {
    BurstParticle *effect = (BurstParticle *)entity;
    EffectPosition local;
    const EffectPosition *origin, *velocity;
    s32 mode, size, variant, soundVolume, duration, ticksPerFrame;
    s16 originX;

    const BurstSpawnTail *spawn;

    /* The retail cursor advances from the frame-set word to the fixed arguments. */
    arguments = (s32 *)arguments + 1;
    spawn = arguments;
    origin = spawn->origin;
    originX = origin->x;
    mode = ((const s32 *)arguments)[-1];
    velocity = spawn->velocity;
    size = spawn->size;
    variant = spawn->variant;
    soundVolume = spawn->soundVolume;
    duration = spawn->duration;

    effect->position.x = originX;
    effect->position.z = origin->z;
    if (mode == 0 || mode == 2 || mode == 4) {
        effect->position.y = origin->y;
    } else {
        effect->position.y = origin->y - size / 2;
    }
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(effect)->position,
                      effect->position.x, effect->position.y, effect->position.z);
    if (velocity) {
        setEffectPosition(&local, velocity->x, velocity->y, velocity->z);
    } else {
        setEffectPosition(&local, 0, -256, 0);
    }
    effect->velocity.x = (local.x * 136 + 0x800) >> 12;
    effect->velocity.y = (local.y * 136 + 0x800) >> 12;
    effect->velocity.z = (local.z * 136 + 0x800) >> 12;
    effect->ticks = 0;
    if (soundVolume != BURST_SILENT) {
        BurstAttachment *entries = burstAttachments;
        s32 index = mode * 9 + variant;
        BurstAttachment *entry = &entries[index];
        effect->sound = entry->sound;
        effect->soundPitch = entry->pitch;
        if (effect->sound != -1) {
            if (soundVolume != BURST_DEFAULT_VOLUME) {
                spawnEntity(ENTITY_TRACKED_SOUND, effect->sound, BURST_SOUND_FLAGS | SOUND_WITH_VOLUME,
                            origin->x, origin->y, origin->z, effect->soundPitch, soundVolume);
            } else {
                spawnEntity(ENTITY_TRACKED_SOUND, effect->sound, BURST_SOUND_FLAGS,
                            origin->x, origin->y, origin->z, effect->soundPitch);
            }
        }
    } else {
        effect->sound = -1;
    }
    duration = minimum(maximum(1, duration), 30);
    ticksPerFrame = 30 / duration;
    effect->width = size;
    effect->height = size;
    effect->sequence = &terrainSpriteFrames->sets[mode];
    effect->color.word = burstColors[mode];
    effect->color.channels.frame = 0;
    effect->ticksPerFrame = ticksPerFrame;
    return 1;
}
