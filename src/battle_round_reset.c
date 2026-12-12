#include "menu_battle_settings.h"

extern s32 chooseRegularCampaignDriver(void);

void resetBattleRoundState(void) {
    s32 player, opponent;

    gBattleState.resumeFromPassword = 0;
    menuBattleSettings.resumeFromPassword = 0;
    for (player = 0; player < gBattleState.playerCount; player++) {
        gBattleState.participants[player].lives = 0;
    }

    if (gBattleState.newMatch) {
        gBattleState.roundNeedsAssetReload = 1;
        for (player = 0; player < gBattleState.playerCount; player++) {
            gBattleState.participants[player].roundWins = 0;
            gBattleState.participants[player].roundLosses = 0;
        }
        gBattleState.roundsCompleted = 0;
    } else {
        if (!gBattleState.advanceWorldAfterRound && (gBattleState.cpuSelectionRule == CPU_CHOOSE_ONCE || gBattleState.cpuSelectionRule == CPU_CHOOSE_MANUALLY)) {
            gBattleState.roundNeedsAssetReload = 0;
        } else {
            gBattleState.roundNeedsAssetReload = 1;
        }
        if (gBattleState.advanceWorldAfterRound == 1 && (u32)++gBattleState.level >= 8) {
            gBattleState.level = 0;
        }
    }

    if (gBattleState.cpuSelectionRule == CPU_CHOOSE_EVERY_WORLD || (gBattleState.cpuSelectionRule == CPU_CHOOSE_ONCE && gBattleState.newMatch)) {
        for (opponent = 0; opponent < gBattleState.cpuCarCount; opponent++) {
            s32 driver, duplicate, j;
            do {
                driver = chooseRegularCampaignDriver();
                duplicate = 0;
                for (j = 0; j < gBattleState.playerCount + opponent; j++) {
                    if (driver == gBattleState.characters[j]) {
                        duplicate = 1;
                    }
                }
            } while (duplicate);
            gBattleState.characters[gBattleState.playerCount + opponent] = driver;
        }
    }
    gBattleState.newMatch = 0;
    gBattleState.roundWinner = -1;
    gBattleState.roundFinished = 0;
    gBattleState.pendingExitReason = 0;
    gBattleState.roundConfirmEnabled = 0;
}
