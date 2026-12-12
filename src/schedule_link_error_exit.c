#include "battle_state.h"
#include "entity_dispatch.h"

void scheduleLinkErrorExit(s32 reason) {
    gBattleState.syncError = reason;
    gBattleState.roundOutcomeEnabled = 0;
    spawnEntity(ENTITY_DELAYED_CALLBACK, 120, requestBattleExit, 1, 1);
}
