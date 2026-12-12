#include "menu_battle_settings.h"
#include "campaign_level.h"


/*
 * The regular opponents fill the cars left after the players, up to the
 * level's limit for the difficulty. A level with a final opponent keeps one
 * of the eight cars for it.
 */
static inline void setCampaignOpponentCount(BattleState *state) {
    s32 limit, players, room, excess;

    limit = campaignLevels[state->level].opponentLimit[state->difficulty];
    players = state->playerCount + state->additionalPlayers;
    if (campaignLevels[state->level].finalOpponent != -1)
        room = 7 - players;
    else
        room = 8 - players;
    /* The smaller of limit and room. */
    excess = limit - room;
    state->cpuCarCount = (excess & (excess >> 31)) + room;
}

/*
 * Prepare the roster for the next campaign battle. A new campaign gives every
 * player two lives and starts at the first level unless a password resume is
 * pending; otherwise the level advances. Computer opponents are then drawn at
 * random, skipping every level's final opponent and anyone already in the
 * roster, and the level's final opponent (or driver 16) takes the next slot.
 */
void prepareCampaignRoster(void) {
    s32 player, opponent, finalOpponent;

    if (gBattleState.campaignStartPending) {
        for (player = 0; player < gBattleState.playerCount; ++player) {
            gBattleState.participants[player].lives = 2;
            gBattleState.participants[player].eliminated = 0;
        }
        for (player = gBattleState.playerCount;
             player < gBattleState.playerCount + gBattleState.additionalPlayers; ++player) {
            gBattleState.participants[player].lives = 2;
            gBattleState.participants[player].eliminated = 1;
        }
        if (!gBattleState.resumeFromPassword) {
            gBattleState.level = 0;
        } else {
            gBattleState.resumeFromPassword = 0;
            menuBattleSettings.resumeFromPassword = 0;
        }
        gBattleState.ending = -1;
    } else {
        ++gBattleState.level;
    }

    setCampaignOpponentCount(&gBattleState);
    gBattleState.rosterCount = gBattleState.playerCount + gBattleState.additionalPlayers
                          + gBattleState.cpuCarCount;

    for (opponent = 0; opponent < gBattleState.cpuCarCount; ++opponent) {
        s32 candidate, j, duplicate;
        u32 level;
        do {
            do {
                candidate = nextGameRandom() % 16;
                for (level = 0; level < 8; ++level) {
                    if (candidate == campaignLevels[level].finalOpponent)
                        break;
                }
            } while (level < 8);
            duplicate = 0;
            for (j = 0; j < gBattleState.playerCount + gBattleState.additionalPlayers + opponent; ++j) {
                if (candidate == gBattleState.characters[j])
                    duplicate = 1;
            }
        } while (duplicate);
        gBattleState.characters[gBattleState.playerCount + gBattleState.additionalPlayers + opponent] = candidate;
    }

    if (gBattleState.rosterCount < 16) {
        finalOpponent = campaignLevels[gBattleState.level].finalOpponent;
        if (finalOpponent != -1)
            gBattleState.characters[gBattleState.rosterCount] = finalOpponent;
        else
            gBattleState.characters[gBattleState.rosterCount] = 16;
    }
    gBattleState.reinforcementsSpawned = 0;
    gBattleState.campaignStartPending = 0;
    gBattleState.upcomingBattle = 0;
    gBattleState.opponentSeenAfterFinalRequest = 0;
    gBattleState.won = 0;
    gBattleState.nextLevel = 0;
    gBattleState.regeneration = 0;
}
