#include "tracked_sound.h"
#include "ground_effect_placement.h"
#include "entity_spawn_args.h"

s32 initializeGroundVortex(struct Entity *entity, void *arguments) {
    GroundAreaEffect *effect = (GroundAreaEffect *)entity;
    u8 *owner;
    EffectPosition *origin;

    owner = NEXT_SPAWN_ARG(arguments, u8 *);
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    effect->owner = owner;
    placeGroundEffect(&effect->matrix, entityHeaderFromPayload(entity), origin);
    entityHeaderFromPayload(effect)->collisionRadius = 0x800;
    effect->scale = 0x200;
    effect->rotationSpeed = 0xA000;
    effect->pitch = 1200;
    effect->soundIndex = 4;
    effect->age = 0;
    effect->rotationY = 0;
    spawnEntity(ENTITY_TRACKED_SOUND, 4,
                SOUND_WITH_OWNER | SOUND_WITH_PITCH | SOUND_WITH_VOLUME, effect, effect->pitch, 255);
    effect->field4C = 0;
    effect->color = 0;
    return spawnCollisionCorners(&effect->cornerEffects, origin, (struct Entity *)effect);
}
