#include "menu_battle_settings.h"
#include "card_state.h"
#include "player_view.h"
#include "heap_block.h"
#include "psyq_memory.h"
#include "card_transfer.h"
#include "card_settings.h"
#include "tim_image.h"

extern const s8 battleCardSettingsFilename[];
extern s32 PsyqStrncmp(const s8 *prefix, const s8 *name, s32 length);

void initializeBattleSettings(void) {
    CardParticipantRecord *cursor;
    s32 character;
    s32 i, status;
#ifdef TM3_OPM17
    s32 firstCharacter = 3;
    enum { INITIAL_EXIT_REASON = 3, INITIAL_ELIMINATION = 1, INITIAL_MATCH_LIMIT = 3 };
#else
    enum { firstCharacter = 0 };
    enum { INITIAL_EXIT_REASON = 4, INITIAL_ELIMINATION = 0, INITIAL_MATCH_LIMIT = 0 };
#endif

    gBattleState.viewportCount = 1;
    gBattleState.linked = 0;
    gBattleState.cpuCarCount = 1;
    for (character = 7; character >= 0; --character)
        gBattleState.characters[character] = firstCharacter;
    gBattleState.level = 0;
    gBattleState.difficulty = 1;
    gBattleState.exitReason = INITIAL_EXIT_REASON;
    gBattleState.options.soundVolume = 8;
    gBattleState.requestingPlayer = 0;
    gBattleState.syncError = 0;
    gBattleState.playbackMode = 0;
    gBattleState.options.screenX = 0;
    gBattleState.options.screenY = 0;
    gBattleState.options.cdVolume = 9;
    gBattleState.options.drawDither = 1;
    gBattleState.options.inGameMenu = 0;
    gBattleState.options.skipDisplayFrames = 0;
    for (i = 3; i >= 0; --i)
        gBattleState.layoutIndex[i] = 0;
    gBattleState.randomSeed = 0x45;
#ifndef TM3_OPM17
    gBattleState.newMatch = 1;
    gBattleState.roundNeedsAssetReload = 1;
    gBattleState.sharedLives = 1;
    gBattleState.campaignStartPending = 1;
#endif
    gBattleState.eliminationMode = INITIAL_ELIMINATION;
    gBattleState.advanceWorldAfterRound = 0;
    gBattleState.matchEndMode = 0;
    gBattleState.matchEndLimit = INITIAL_MATCH_LIMIT;
    gBattleState.roundsCompleted = 0;
    gBattleState.cpuSelectionRule = CPU_CHOOSE_ONCE;
#ifdef TM3_OPM17
    gBattleState.newMatch = 1;
    gBattleState.roundNeedsAssetReload = 1;
    gBattleState.sharedLives = 1;
#endif
    gBattleState.additionalPlayers = 0;
    gBattleState.resumeFromPassword = 0;
#ifdef TM3_OPM17
    gBattleState.campaignStartPending = 1;
#endif
    gBattleState.reinforcementsSpawned = 0;
    gBattleState.upcomingBattle = 0;
    gBattleState.opponentSeenAfterFinalRequest = 0;
    gBattleState.ending = -1;
    gBattleState.won = 0;

    for (i = 0; i < 8; ++i) {
        gBattleState.participants[i].lives = 2;
        gBattleState.participants[i].settings.vibrationEnabled = 1;
        gBattleState.participants[i].settings.abbreviatedDisplay = 0;
        gBattleState.participants[i].settings.savedViewMode = CAMERA_FAR;
        setDefaultControllerBindings(&gBattleState, i, 0);
        setDefaultControllerBindings(&gBattleState, i, 1);
        setDefaultControllerBindings(&gBattleState, i, 2);
    }

    resetCardTransferState(0);
    do {
        status = pollCardContents(0);
    } while (status == CARD_TRANSFER_PENDING && getCardFormatState() != CARD_UNFORMATTED);

    if (getCardFormatState() == CARD_FORMATTED && status == CARD_TRANSFER_COMPLETE) {
        for (i = 0; i < CARD_SLOT_COUNT; ++i) {
            const s8 *name = cardSlotFilename(i);
            if (!name)
                continue;
            if (name != (const s8 *)-1 && PsyqStrncmp(battleCardSettingsFilename, name, 18) == 0)
                break;
        }
        if (i < CARD_SLOT_COUNT) {
            setGameHeapStart(getAlignedAssetLoadBase());
            resetGameHeap();
            cursor = allocateHeapBlock(CARD_SETTINGS_TRANSFER_BYTES);
            if (cursor) {
                s32 player;
                CardSettings *settings;

                while (!pollCardSettingsReadComplete(i, cursor)) {
                }
                settings = (CardSettings *)cursor;
                gBattleState.options = settings->options;
                cursor = settings->participants;
                for (player = 0; player < 4; ++player) {
                    memcpy(&gBattleState.participants[player].settings, *cursor, sizeof(*cursor));
                    ++cursor;
                }
                freeHeapBlock(settings);
            }
        }
    }
    resetCardTransferState(0);
    menuBattleSettings = gBattleState;
}
