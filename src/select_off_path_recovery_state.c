#include "actor_update.h"

StateAddress selectOffPathRecoveryState(ActorUpdate *actor) {
    if (actor->node >= 0)
        goto inactive;
    if (!actor->savedState)
        actor->savedState = actor->state;
    return (StateAddress)steerActorOffPath;

inactive:
    return 0;
}
