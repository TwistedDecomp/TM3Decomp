#include "cd_playlist.h"
#include "battle_state.h"
#include "entity_dispatch.h"
#include "map_settings.h"
#include "campaign_level.h"

#include "vehicle_spawn.h"

void updateCampaignRound(void) {
    s32 opponents = countComputerVehicles(0);
    s32 driver, transition;

    if (opponents <= activeMapSettings->reinforcementThreshold && !gBattleState.reinforcementsSpawned) {
        if (activeMapSettings->spawnCount + gBattleState.playerCount + gBattleState.additionalPlayers
            < gBattleState.rosterCount) {
            gBattleState.regeneration = 1;
            spawnEntity(ENTITY_DELAYED_CALLBACK, 90, setDelayedWord, 2, &gBattleState.regeneration, 0);
            gBattleState.reinforcementsSpawned = 1;
            for (driver = activeMapSettings->spawnCount + gBattleState.playerCount + gBattleState.additionalPlayers;
                 driver < gBattleState.rosterCount; ++driver) {
                spawnBattleVehicle(driver, 0, 0, 0, 0, 0, 0, 0);
            }
            opponents = countComputerVehicles(0);
        }
    }

    if (gBattleState.playerVehicleCount && opponents) {
        /* A regular respawn can satisfy this before the 240-tick boss callback. */
        if (gBattleState.upcomingBattle && opponents > 0) {
            gBattleState.upcomingBattle = 0;
            gBattleState.opponentSeenAfterFinalRequest = 1;
        }
        return;
    }
    if (!opponents) {
        s32 finalSlot = gBattleState.rosterCount;
        if (finalSlot < 16 && (u32)gBattleState.characters[finalSlot] < 16) {
            if (gBattleState.upcomingBattle) {
                return;
            }
            if (!gBattleState.opponentSeenAfterFinalRequest) {
                s32 track, firstTrack;

                gBattleState.upcomingBattle = 1;
                spawnEntity(ENTITY_DELAYED_CALLBACK, 240, spawnBattleVehicle, 8, finalSlot, 0, 0, 0, 0, 0, 0, 0);
                track = getCdAudioTrackCount();
                firstTrack = campaignLevels[gBattleState.level].track + 24;
#ifdef TM3_OPM17
                spawnEntity(ENTITY_DELAYED_CALLBACK, 120, playCdTrackList, 5, 2, track - firstTrack,
                            16, gBattleState.level, gBattleState.options.cdVolume);
#else
                spawnEntity(ENTITY_DELAYED_CALLBACK, 120, playCdTrackList, 4, 2, setIntroTrackMixVolume,
                              track - firstTrack, gBattleState.level);
#endif
                return;
            }
            gBattleState.opponentSeenAfterFinalRequest = 0;
        }
        if (gBattleState.level == 7) {
            transition = gBattleState.options.inGameMenu ? 1 : 4;
            if (gBattleState.playerCount + gBattleState.additionalPlayers == 1 && gBattleState.difficulty) {
                gBattleState.ending = gBattleState.characters[0] + 2;
            }
            gBattleState.won = 1;
        } else {
            transition = 3;
            gBattleState.nextLevel = 1;
        }
    } else {
        s32 player;
        s32 allEliminated = 1;

        for (player = 0; player < gBattleState.playerCount + gBattleState.additionalPlayers; ++player) {
            if (!gBattleState.participants[player].eliminated)
                allEliminated = 0;
        }
        if (!allEliminated)
            return;
        transition = gBattleState.options.inGameMenu ? 1 : 4;
    }
    spawnEntity(ENTITY_DELAYED_CALLBACK, 120, requestBattleExit, 1, transition);
    gBattleState.roundOutcomeEnabled = 0;
}
