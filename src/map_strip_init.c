#include "scaled_position.h"
#include "tracked_sound.h"
#include "entity_spawn_args.h"
#include "map_strip.h"
#include "map_settings.h"

extern u8 overlayTintRed, overlayTintGreen, overlayTintBlue;
extern s32 overlayTintIndex;

s32 initializeMapStrip(struct Entity *entity, void *arguments) {
    StripEffect *strip = (StripEffect *)entity;
    Matrix *matrix;
    EffectPosition *origin, axis;
    s32 velocity[3];
    s32 *motion = velocity;
    s32 speed;
    MapSettings *settings;

    strip->owner = NEXT_SPAWN_ARG(arguments, u8 *);
    matrix = NEXT_SPAWN_ARG(arguments, Matrix *);
    strip->orientation = *matrix;
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    setEffectPosition(&strip->start, origin->x, origin->y, origin->z);
    setEffectPosition(&strip->end, origin->x, origin->y, origin->z);
    setEffectPosition(&strip->previous, origin->x, origin->y, origin->z);
    speed = NEXT_SPAWN_ARG(arguments, s32);
    setEffectPosition(&axis, matrix->m[2], matrix->m[5], matrix->m[8]);
    gteScaleVec16To32Q12(motion, speed, &axis.x);
    setEffectPosition(&strip->velocity, motion[0], motion[1], motion[2]);
    strip->lifetime = NEXT_SPAWN_ARG(arguments, s32);
    strip->damage = NEXT_SPAWN_ARG(arguments, s32);
    strip->impactImpulse = NEXT_SPAWN_ARG(arguments, s32);
    strip->sound = 14;
    strip->age = 0;
    strip->stopped = 0;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(entity)->position,
                      strip->end.x, strip->end.y, strip->end.z);

    spawnEntity(ENTITY_TRACKED_SOUND, strip->sound,
                SOUND_WITH_OWNER | SOUND_WITH_PITCH | SOUND_WITH_VOLUME, entity, 0x49C, 0xA0);
    spawnEntity(ENTITY_TRACKED_SOUND, strip->sound, 0);
    settings = activeMapSettings;
    overlayTintRed = settings->color15[0];
    overlayTintGreen = settings->color15[1];
    overlayTintBlue = settings->color15[2];
    overlayTintIndex = 1;
    return 1;
}
