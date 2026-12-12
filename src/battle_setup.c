#include "game_random.h"
#include "menu_battle_settings.h"
#include "battle_random.h"
#include "link_state.h"
#include "viewport_layout.h"

extern s32 chooseRegularCampaignDriver(void);
extern void prepareCampaignRoster(void);
extern void resetBattleRoundState(void);

void prepareBattleRound(void) {
    s32 nextMode = gBattleState.exitReason;
    s32 previousMode = gBattleState.playbackMode;
    s32 driver;
    s32 random;

    if (nextMode == 4) {
        gBattleState.battleMode = 2;
    } else if (nextMode == 1 &&
               (previousMode == 0 || previousMode == 3 || previousMode == 1) &&
               gBattleState.options.inGameMenu != 0) {
        gBattleState.battleMode = 1;
    } else {
        gBattleState.battleMode = 0;
    }

    if (gBattleState.linked == 0) {
        gBattleState.randomSeed = sampleBattleRandomSeed();
        setGameRandomState(gBattleState.randomSeed);
    }

    if (nextMode == 1) {
        gBattleState.viewportCount = 1;
        gBattleState.linked = 0;
        random = nextGameRandom();
        gBattleState.layoutIndex[gBattleState.viewportCount - 1] =
            random % viewportLayoutTables[gBattleState.viewportCount - 1]->count;
        gBattleState.eliminationMode = 1;
        gBattleState.advanceWorldAfterRound = 0;
        gBattleState.matchEndMode = 0;
        gBattleState.matchEndLimit = 0;
        gBattleState.newMatch = 1;
        if (previousMode != 0 && previousMode != 1) {
            gBattleState.cpuSelectionRule = CPU_CHOOSE_MANUALLY;
            gBattleState.cpuCarCount = gBattleState.rosterCount - gBattleState.viewportCount;
        } else {
            gBattleState.cpuSelectionRule = CPU_CHOOSE_ONCE;
            gBattleState.level = nextGameRandom() % 8;
            random = nextGameRandom();
            gBattleState.cpuCarCount = random % (8 - gBattleState.viewportCount) + 1;
            gBattleState.characters[0] = chooseRegularCampaignDriver();
        }
    } else if (nextMode == 4) {
        nextMode = 1;
        gBattleState.difficulty = 0;
        gBattleState.viewportCount = 1;
        gBattleState.cpuSelectionRule = CPU_CHOOSE_MANUALLY;
        gBattleState.linked = 0;
        gBattleState.eliminationMode = 1;
        gBattleState.advanceWorldAfterRound = 0;
        gBattleState.matchEndMode = 0;
        gBattleState.matchEndLimit = 0;
        gBattleState.newMatch = 1;
        gBattleState.cpuCarCount = 15;
        for (driver = 0; driver < 16; ++driver) {
            if (driver == 14 || driver == 15) {
                --gBattleState.cpuCarCount;
            } else {
                gBattleState.characters[driver] = driver;
            }
        }
    } else if (previousMode != 3 || nextMode != 3) {
        gBattleState = menuBattleSettings;
        if (gBattleState.linked != 0) {
            setGameRandomState(gBattleState.randomSeed);
        }
    }

    gBattleState.playerCount = gBattleState.viewportCount + gBattleState.linked;
    gBattleState.syncError = 0;
    gBattleState.rosterCount = gBattleState.playerCount + gBattleState.cpuCarCount;
    switch (gBattleState.eliminationMode) {
    case 0:
        prepareCampaignRoster();
        break;
    case 1:
        resetBattleRoundState();
        break;
    }

    if (previousMode == 0 || gBattleState.battleMode == 2 ||
        (nextMode == 3 && (previousMode == 1 || previousMode == 2 || shouldReloadRoundAssets() != 0)) ||
        (nextMode == 1 && previousMode == 1)) {
        gBattleState.reloadBattleAssets = 1;
    } else {
        gBattleState.reloadBattleAssets = 0;
    }

    gBattleState.playbackMode = nextMode;
    gBattleState.exitReason = 0;
    gBattleState.roundOutcomeEnabled = 1;
    gBattleState.vehicleCount = 0;
    gBattleState.opponentVehicleCount = 0;
    gBattleState.playerVehicleCount = 0;
    if (gBattleState.battleMode == 0) {
        if (gBattleState.linked == 0) {
            closeLinkPort();
        }
    } else {
        openLinkPort();
        configureLinkWait(LINK_WAIT_VBLANK, 5);
    }
}
