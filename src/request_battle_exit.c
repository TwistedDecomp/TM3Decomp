#include "battle_state.h"

void requestBattleExit(s32 reason) {
    gBattleState.exitReason = reason;
}
