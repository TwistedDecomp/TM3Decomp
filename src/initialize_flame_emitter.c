#include "entity_spawn_args.h"
#include "entity_spawn.h"
#include "owner_effect_transform.h"

s32 initializeFlameEmitter(FlameEmitter *effect, void *arguments) {
    s32 c;
    s32 m;

    effect->owner = NEXT_SPAWN_ARG(arguments, u8 *);
    effect->lifetime = NEXT_SPAWN_ARG(arguments, s32);
    c = NEXT_SPAWN_ARG(arguments, s32);
    effect->age = 0;
    m = 1 - ((1 - c) & ((1 - c) >> 31));
    c = ((30 - m) & ((30 - m) >> 31)) + m;
    effect->parameter = c;
    return updateJitteredEffectTransform(effect);
}
