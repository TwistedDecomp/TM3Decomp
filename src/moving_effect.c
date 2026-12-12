#include "entity_spawn_args.h"
#include "moving_effect.h"

s32 initMovingEffect(struct Entity *entity, void *arguments) {
    MovingEffect *effect = (MovingEffect *)entity;
    EffectPosition *origin;
    TerrainFrameSet *sequences;

    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    setEffectPosition(&effect->current, origin->x, origin->y, origin->z);
    setEffectPosition(&effect->previous, origin->x, origin->y, origin->z);
    {
        EffectPosition *direction = NEXT_SPAWN_ARG(arguments, EffectPosition *);
        sequences = terrainEffectFrameSets;
        setEffectPosition(&effect->direction, direction->x, direction->y, direction->z);
    }
    effect->mapEntryDamage = 800;
    entityHeaderFromPayload(entity)->collisionRadius = 100;
    effect->field38 = 0;
    effect->frameTicks = 0;
    effect->frame = 0;
    effect->sequence = &sequences[3];
    return 1;
}
