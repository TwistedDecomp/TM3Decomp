#include "actor_update.h"

extern StateAddress steerActorAlongRoute(ActorUpdate *actor);

StateAddress updateActorPickupBehavior(ActorUpdate *actor) {
    s32 state;
    s16 health;

    state = actor->behavior;
    if (state == ACTOR_SEEK_TARGET || state == ACTOR_TRACK_TARGET_NODE || state == ACTOR_ROAM || state == ACTOR_TIMED_ROAM) {
        health = actor->healthFraction;
        if (health > actor->pickupHealthThreshold) {
            return 0;
        }
        if (actor->pursuitTarget != 0) {
            if (actor->pursuitTarget->healthFraction < health) {
                return 0;
            }
        }
        if (setActorPickupPath(actor) == 0) {
            goto noTransition;
        }
        setActorOwner(actor, 0, 0);
        actor->behavior = ACTOR_SEEK_HEALTH;
    } else {
        if (state != ACTOR_SEEK_HEALTH) {
            return 0;
        }
        health = actor->healthFraction;
        if (health <= actor->pickupHealthThreshold) {
            return 0;
        }
        if (chooseActorBehaviorPath(actor) == 0) {
            goto noTransition;
        }
    }

    return (StateAddress)steerActorAlongRoute;

noTransition:
    return 0;
}
