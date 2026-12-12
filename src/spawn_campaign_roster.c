#include "map_settings.h"

#include "vehicle_spawn.h"
#include "battle_state.h"

void spawnCampaignRoster(void) {
    s32 i;
    s32 count;
    s32 difference;
    BattleState *state = &gBattleState;
    s32 active = state->playerCount;
    s32 extra = state->additionalPlayers;
    s32 limit = state->rosterCount;
    s32 mapCount = activeMapSettings->spawnCount;

    /* Keep the smaller of the requested count and the limit. */
    difference = mapCount + active + extra - limit;
    count = (difference & (difference >> 31)) + limit;
    if (count > 0) {
        i = 0;
        do {
            spawnBattleVehicle(i, 0, 0, 0, 0, 0, 0, 0);
            i++;
        } while (i < count);
    }
}
