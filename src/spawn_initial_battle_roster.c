#include "vehicle_spawn.h"
#include "battle_state.h"

void spawnInitialBattleRoster(void) {
    switch (gBattleState.eliminationMode) {
    case 0:
        spawnCampaignRoster();
        break;
    case 1:
        spawnEliminationRoster();
        break;
    }
}
