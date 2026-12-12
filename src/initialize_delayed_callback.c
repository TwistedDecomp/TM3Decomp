#include "entity_spawn_args.h"
#include "delayed_callback.h"

s32 initializeDelayedCallback(DelayedCallback *effect, void *arguments) {
    s32 i;

    effect->ticksRemaining = NEXT_SPAWN_ARG(arguments, s32);
    effect->callback = NEXT_SPAWN_ARG(arguments, DelayedFunction);
    effect->argumentCount = NEXT_SPAWN_ARG(arguments, s32);
    for (i = 0; i < effect->argumentCount; i++) {
        effect->arguments[i] = NEXT_SPAWN_ARG(arguments, s32);
    }
    return 1;
}
