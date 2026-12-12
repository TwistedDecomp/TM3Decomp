#include "actor_update.h"
#include "battle_vehicle.h"

#include "battle_state.h"

void considerDamageSourceAsTarget(ActorUpdate *actor, ActorUpdate *source, s32 damage) {
    s32 *totals;
    s32 playerIndex, behavior, i;

    if (!isBattleVehicleRegistered(source))
        return;
    if (actor->mode != 2 || source->mode != 1)
        return;
    behavior = actor->behavior;
    if (behavior != ACTOR_ROAM && behavior != ACTOR_SEEK_TARGET && behavior != ACTOR_TIMED_ROAM)
        return;

    totals = actor->damageByPlayer;
    playerIndex = ((BattleVehicle *)source)->playerIndex;
    totals[playerIndex] = (u32)totals[playerIndex] + damage;
    if (source->pursuerCount >= source->pursuerLimit)
        return;
    if (actor->damageByPlayer[((BattleVehicle *)source)->playerIndex] <= actor->driveSettings->damageTargetThreshold)
        return;

    for (i = gBattleState.rosterCount - 1; i >= 0; i--)
        actor->damageByPlayer[i] = 0;

    if (setActorPathToNode(actor, source->node)) {
        setActorOwner(actor, source, 0);
        actor->behavior = ACTOR_TRACK_TARGET_NODE;
    }
}
