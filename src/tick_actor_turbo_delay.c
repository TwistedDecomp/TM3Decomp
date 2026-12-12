#include "actor_update.h"

void tickActorTurboDelay(ActorUpdate *actor) {
    s16 delay = actor->turboDelay;
    if (delay < 0)
        return;
    if (delay == 0)
        actor->turboFrames = 4;
    actor->turboDelay = (s16)((u16)actor->turboDelay - 1);
}
