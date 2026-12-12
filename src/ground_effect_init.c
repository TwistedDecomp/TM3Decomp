#include "tracked_sound.h"
#include "ground_effect_placement.h"
#include "entity_spawn_args.h"

s32 initializeGroundEffect(struct Entity *entity, void *arguments) {
    GroundEffect *effect = (GroundEffect *)entity;
    u8 *owner;
    s32 variant;
    EffectPosition *origin;

    variant = NEXT_SPAWN_ARG(arguments, s32);
    owner = NEXT_SPAWN_ARG(arguments, u8 *);
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    effect->variant = variant;
    effect->owner = owner;
    placeGroundEffect(&effect->matrix, entityHeaderFromPayload(entity), origin);
    entityHeaderFromPayload(effect)->collisionRadius = 28;
    spawnEntity(ENTITY_TRACKED_SOUND, 20,
                SOUND_WITH_OWNER | SOUND_WITH_PITCH | SOUND_WITH_VOLUME, effect, 0x366, 0x3FFF);
    return 1;
}
