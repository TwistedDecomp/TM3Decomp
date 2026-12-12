#include "vehicle_spawn.h"
#include "battle_state.h"

void spawnEliminationRoster(void) {
    BattleState *battle = &gBattleState;
    int i = 0;

    if (battle->rosterCount > 0) {
        BattleState *held = &gBattleState;
        do {
            spawnBattleVehicle(i, 0, 0, 0, 0, 0, 0, 0);
            i++;
        } while (i < held->rosterCount);
    }
}
