#ifndef TM3_BATTLE_STATE_H
#define TM3_BATTLE_STATE_H

#include "controller_bindings.h"

typedef struct {
    BindingProfile bindings[3];
    u8 reserved72[2];
    u32 vibrationEnabled, abbreviatedDisplay, savedViewMode;
} BattleParticipantSettings;

typedef struct {
    BattleParticipantSettings settings;
    s32 lives;
    s32 roundWins, roundLosses;
    s32 eliminated;
} BattleParticipant;

typedef struct {
    s32 screenX, screenY;
    s32 soundVolume, cdVolume;
    s32 drawDither;
    s32 inGameMenu, skipDisplayFrames;
} BattleOptions;

typedef struct BattleState {
    s32 viewportCount;
    s32 linked;
    s32 playerCount;
    s32 cpuCarCount;
    s32 rosterCount;
    s32 level;
    s32 characters[16];
    BattleOptions options;
    s32 layoutIndex[4];
    u32 randomSeed;
    s32 difficulty;
    s32 requestingPlayer, playbackMode, exitReason, battleMode, reloadBattleAssets;
    s32 syncError;
    s32 eliminationMode, roundOutcomeEnabled, sharedLives;
    s32 additionalPlayers;
    s32 resumeFromPassword;
    s32 won;
    s32 nextLevel;
    s32 regeneration;
    s32 campaignStartPending, reinforcementsSpawned;
    s32 upcomingBattle;
    s32 opponentSeenAfterFinalRequest, ending;
    s32 advanceWorldAfterRound;
    s32 matchEndMode, matchEndLimit;
    s32 cpuSelectionRule;
    s32 roundWinner, roundFinished, pendingExitReason, roundConfirmEnabled;
    s32 roundsCompleted, newMatch, roundNeedsAssetReload;
    BattleParticipant participants[8];
    s32 vehicleCount;
    s32 opponentVehicleCount, playerVehicleCount;
    struct BattleVehicle *vehicles[16];
} BattleState;

enum { LINK_RULE_BLOCK_BYTES = 11 * sizeof(s32) };

s32 sendCampaignRulesFromHost(BattleState *state);
s32 exchangeLinkedBattleSettings(BattleState *state);
s32 exchangeLinkRulesForBattleMode(BattleState *state);

extern BattleState gBattleState;
s32 countComputerVehicles(s32 viewport);
s32 countVehiclesOutsideViewport(s32 viewport);
s32 countBattleOpponents(s32 viewport);
void initializeBattleSettings(void);
void prepareBattleRound(void);
void requestBattleExit(s32 reason);
s32 shouldReloadRoundAssets(void);
void setDelayedWord(void *address, s32 value);
void updateDeathmatchWorldRule(void);
void drawDeathmatchWorldRule(u8 *buffer, s32 labelEndX, s32 rowY);
void updateMatchEndLimit(void);
void updateMatchEndMode(void);
void drawMatchEndMode(u8 *buffer, s32 labelEndX, s32 rowY);
s32 hasConfiguredCpuCars(void);
void updateCpuSelectionRule(void);
void drawCpuSelectionRule(u8 *buffer, s32 labelEndX, s32 rowY);

enum { CPU_CHOOSE_ONCE, CPU_CHOOSE_EVERY_WORLD, CPU_CHOOSE_MANUALLY };
enum { ROUND_EXIT_IN_GAME_MENU = 1, ROUND_EXIT_CONTINUE = 3, ROUND_EXIT_FRONT_END = 4 };
enum { MATCH_LIMIT_COMPLETED_ROUNDS, MATCH_LIMIT_PLAYER_WINS };
void updateBattleRoundOutcome(void);
void announcePlayerMatchLoss(s32 player, s32 viewport);
void updateCampaignRound(void);
void updateEliminationRound(void);
void drawBattleMessages(u8 *frame);

#endif
