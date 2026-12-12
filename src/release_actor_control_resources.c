#include "heap_block.h"
#include "actor_update.h"

void releaseActorControlResources(ActorUpdate *actor) {
    setActorOwner(actor, 0, 0);
    reassignRemainingActorPhases(actor);
    if (actor->weapons[WEAPON_SLOT_REMOTE].active) {
        requestEntityRemoval(actor->weapons[WEAPON_SLOT_REMOTE].active);
        actor->weapons[WEAPON_SLOT_REMOTE].active = 0;
        actor->remoteBombCountdown = -1;
    }
    if (actor->weapons[WEAPON_SLOT_RAIN].active) {
        requestEntityRemoval(actor->weapons[WEAPON_SLOT_RAIN].active);
        actor->weapons[WEAPON_SLOT_RAIN].active = 0;
    }
    if (actor->weapons[WEAPON_SLOT_SPECIAL].active) {
        requestEntityRemoval(actor->weapons[WEAPON_SLOT_SPECIAL].active);
        actor->weapons[WEAPON_SLOT_SPECIAL].active = 0;
    }
    freeHeapBlock(actor->damageByPlayer);
    freeHeapBlock(actor->targetEntries);
}
