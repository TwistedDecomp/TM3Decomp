#include "battle_state.h"
#include "battle_vehicle.h"
#include "entity_dispatch.h"
#include "input_slot.h"

static inline void setMatchExitReason(void) {
    if (gBattleState.options.inGameMenu)
        gBattleState.pendingExitReason = ROUND_EXIT_IN_GAME_MENU;
    else
        gBattleState.pendingExitReason = ROUND_EXIT_FRONT_END;
}

void updateEliminationRound(void) {
    s32 player, index, winner;

    if (gBattleState.pendingExitReason) {
        s32 confirmed;
        if (gBattleState.roundConfirmEnabled) {
            player = confirmed = 0;
            for (; player < gBattleState.playerCount; player++) {
                if (controllerInputSlots[player].buttons & 0x40)
                    confirmed = 1;
            }
            if (confirmed) {
                spawnEntity(ENTITY_DELAYED_CALLBACK, 60, requestBattleExit, 1, gBattleState.pendingExitReason);
                spawnEntity(ENTITY_TRACKED_SOUND, 17, 0);
                gBattleState.roundFinished = 0;
                gBattleState.roundOutcomeEnabled = 0;
            }
        }
        return;
    }

    if (gBattleState.playerVehicleCount != 0 &&
        (gBattleState.playerVehicleCount != 1 || gBattleState.opponentVehicleCount != 0))
        return;
    if (gBattleState.playerVehicleCount == 1 && gBattleState.playerCount == 1 && !gBattleState.cpuCarCount)
        return;

    winner = -1;
    for (index = 0; index < gBattleState.vehicleCount; index++) {
        BattleVehicle *vehicle = gBattleState.vehicles[index];
        if (vehicle->mode == 1)
            winner = vehicle->viewport;
    }
    if (gBattleState.playerVehicleCount == 1) {
        gBattleState.roundWinner = winner;
        gBattleState.participants[winner].roundWins++;
    }
    for (player = 0; player < gBattleState.playerCount; player++) {
        if (player != winner)
            gBattleState.participants[player].roundLosses++;
    }

    gBattleState.roundFinished = 1;
    gBattleState.roundsCompleted++;
    spawnEntity(ENTITY_DELAYED_CALLBACK, 150, setDelayedWord, 2, &gBattleState.roundConfirmEnabled, 1);
    if (gBattleState.playbackMode == 1) {
        s32 reason = ROUND_EXIT_FRONT_END;
        if (gBattleState.options.inGameMenu)
            reason = ROUND_EXIT_IN_GAME_MENU;
        spawnEntity(ENTITY_DELAYED_CALLBACK, 120, requestBattleExit, 1, reason);
        gBattleState.roundOutcomeEnabled = 0;
        return;
    }

    gBattleState.pendingExitReason = ROUND_EXIT_CONTINUE;
    if (gBattleState.matchEndMode == MATCH_LIMIT_COMPLETED_ROUNDS) {
        if (gBattleState.matchEndLimit && gBattleState.roundsCompleted == gBattleState.matchEndLimit)
            setMatchExitReason();
    } else {
        for (player = 0; player < gBattleState.playerCount; player++) {
            if (gBattleState.participants[player].roundWins == gBattleState.matchEndLimit)
                setMatchExitReason();
        }
    }
}
