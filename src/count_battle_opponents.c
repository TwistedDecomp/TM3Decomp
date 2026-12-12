#include "battle_state.h"

s32 countBattleOpponents(s32 viewport) {
    switch (gBattleState.eliminationMode) {
    case 0:
        return countComputerVehicles(viewport);
    case 1:
        return countVehiclesOutsideViewport(viewport);
    default:
        return -1;
    }
}
