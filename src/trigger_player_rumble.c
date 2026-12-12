#include "controller_output.h"
#include "battle_state.h"

void triggerPlayerRumble(s32 player, s32 preset) {
    if (player < gBattleState.viewportCount) {
        applyControllerPreset(player, preset);
    }
}
