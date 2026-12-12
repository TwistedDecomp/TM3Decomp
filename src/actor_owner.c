#include "battle_state.h"
#include "actor_update.h"


void setActorOwner(ActorUpdate *actor, ActorUpdate *newTarget, ActorTarget *data) {
    ActorUpdate *target;
    s32 i;

    for (i = gBattleState.rosterCount - 1; i >= 0; --i) {
        actor->damageByPlayer[i] = 0;
    }
    if (actor->pursuitTarget) {
        --actor->pursuitTarget->pursuerCount;
    }
    actor->pursuitTarget = newTarget;
    actor->pursuitContact = data;
    target = actor->pursuitTarget;
    if (target) {
        ++target->pursuerCount;
        actor->pursuitNode = actor->pursuitTarget->node;
    } else {
        actor->pursuitNode = -1;
    }
}
