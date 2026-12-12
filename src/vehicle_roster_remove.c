#include "battle_state.h"
#include "battle_vehicle.h"
#include "entity_voice.h"
#include "vehicle_spawn.h"


void unregisterBattleVehicle(BattleVehicle *vehicle) {
    s32 i, j;

    for (i = 0; i < gBattleState.vehicleCount; ++i) {
        if (gBattleState.vehicles[i] == vehicle) {
            break;
        }
    }
    /* Retail also compares the trailing slot when the scan reaches the count. */
    if (gBattleState.vehicles[i] != vehicle) {
        return;
    }
    for (j = 0; j < 5; ++j) {
        if (vehicle == playerViews[j].selectedEntity) {
            playerViews[j].selectedEntity = 0;
        }
    }
    if (gBattleState.roundOutcomeEnabled) {
        switch (gBattleState.eliminationMode) {
        case 0:
            handleBattleVehicleRespawn(vehicle->playerIndex, vehicle->viewport);
            break;
        case 1:
            announcePlayerMatchLoss(vehicle->playerIndex, vehicle->viewport);
            break;
        }
    }
    for (; i < gBattleState.vehicleCount - 1; ++i) {
        gBattleState.vehicles[i] = gBattleState.vehicles[i + 1];
    }
    --gBattleState.vehicleCount;
    if (vehicle->playerIndex < gBattleState.playerCount) {
        --gBattleState.playerVehicleCount;
    } else {
        --gBattleState.opponentVehicleCount;
    }
}
