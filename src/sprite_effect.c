#include "tracked_sound.h"
#include "entity_spawn_args.h"
#include "sprite_effect.h"
#include "animated_effect.h"
#include "entity_storage.h"
#include "effect_spawn_callbacks.h"

TerrainFrameSet *terrainEffectFrameSets = 0;

s32 initSpriteEffect(struct Entity *entity, void *arguments) {
    SpriteEffectParameters *params = *(SpriteEffectParameters **)arguments;
    SpriteEffect *sprite = (SpriteEffect *)entity;
    EntityHeader *header = entityHeaderFromPayload(entity);

    sprite->position.x = params->position.x;
    sprite->position.y = params->position.y;
    sprite->position.z = params->position.z;
    setEffectPosition((EffectPosition *)header->position, sprite->position.x,
                      sprite->position.y, sprite->position.z);
    sprite->frameTicks = 0;
    sprite->duration = params->duration;
    sprite->fieldA = 10;
    sprite->attachmentKind = 10;
    sprite->ticks = 0;
    sprite->elapsed = 0;
    sprite->fieldD = 20;
    sprite->sequence = terrainEffectFrameSets + params->sequence;
    sprite->width = params->width;
    sprite->height = params->height;
    sprite->red = 128;
    sprite->green = 128;
    sprite->blue = 128;
    sprite->frame = 0;
    sprite->flags = params->flags;
    header->collisionRadius = sprite->width / 2;
    spawnEntity(ENTITY_TRACKED_SOUND, sprite->attachmentKind,
                SOUND_WITH_OWNER | SOUND_WITH_PITCH, entity, 0x578);
    return 1;
}

static inline s32 maximum(s32 a, s32 b) {
    s32 difference = a - b;
    return a - (difference & (difference >> 31));
}

static inline void initializeAnimation(AnimatedEffect *effect, void *arguments) {
    EffectPosition *origin;
    EffectOffset *offset;
    TerrainFrameSet *sequence;

    effect->field2C = NEXT_SPAWN_ARG(arguments, u16);
    effect->owner = NEXT_SPAWN_ARG(arguments, struct Entity *);
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    setEffectPosition(&effect->current, origin->x, origin->y, origin->z);
    setEffectPosition(&effect->previous, origin->x, origin->y, origin->z);
    offset = NEXT_SPAWN_ARG(arguments, EffectOffset *);
    if (offset) {
        effect->offset = *offset;
    } else {
        setEffectPosition(&effect->offset.position, 0, 0, 0);
    }
    effect->width = NEXT_SPAWN_ARG(arguments, u16);
    effect->height = NEXT_SPAWN_ARG(arguments, u16);
    effect->duration = NEXT_SPAWN_ARG(arguments, u16);
    effect->extent = maximum(effect->width, effect->height);
    sequence = terrainEffectFrameSets;
    effect->age = 0;
    effect->contactDamage = 4;
    entityHeaderFromPayload(effect)->collisionRadius = effect->extent;
    effect->sequence = sequence;
    effect->frame = sequence->count - 1;
    effect->frameTicks = 0;
    effect->ticksPerFrame = effect->duration / maximum(1, sequence->count);
}

s32 initAnimatedEffect(struct Entity *entity, void *arguments) {
    initializeAnimation((AnimatedEffect *)entity, arguments);
    return 1;
}
