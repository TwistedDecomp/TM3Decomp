#include "battle_state.h"
#include "actor_update.h"

void reassignRemainingActorPhases(ActorUpdate *removed) {
    BattleState *battle = &gBattleState;
    s32 i;
    s32 phase = 0;
    for (i = battle->vehicleCount - 1; i >= 0; i--) {
        ActorUpdate *actor = (ActorUpdate *)battle->vehicles[i];
        if (actor != removed) {
            actor->phase = phase % 4;
            phase++;
        }
    }
}
