#include "battle_state.h"

s32 shouldReloadRoundAssets(void) {
    BattleState *state = &gBattleState;

    switch (state->eliminationMode) {
    case 0:
        return 1;
    case 1:
        return state->roundNeedsAssetReload;
    default:
        return 1;
    }
}
