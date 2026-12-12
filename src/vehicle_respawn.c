#include "gte_vector.h"
#include "game_random.h"
#include "entity_dispatch.h"
#include "battle_state.h"
#include "hud_message_queue.h"
#include "tile_map.h"
#include "vehicle_spawn.h"

extern const char allyKilledText[], livesLeftFormat[], oneLifeLeftText[], noLivesLeftText[];
extern MapEntry *mapEntries;

static inline void schedulePlayerRespawn(s32 player) {
    spawnEntity(ENTITY_DELAYED_CALLBACK, 150, spawnBattleVehicle, 8, player, 0, 0, 0, 0, 0, 0, 0);
}

static inline void announceLives(s32 viewport, s32 lives) {
    if (lives >= 2) {
        queueHudMessage(viewport, livesLeftFormat, lives);
    } else {
        queueHudMessage(viewport, oneLifeLeftText);
    }
}

void handleBattleVehicleRespawn(s32 player, s32 viewport) {
    s32 screen, lives, donor;

    if (player == gBattleState.rosterCount) {
        return;
    }
    if (player >= gBattleState.playerCount + gBattleState.additionalPlayers) {
        s32 pointIndex;
        for (pointIndex = 0; pointIndex < 128; ++pointIndex) {
            if (activeTileMap->spawnPoints[pointIndex].kind == 4) {
                u32 entryOffset = activeTileMap->spawnPoints[pointIndex].entry * sizeof(MapEntry);
                MapEntry *entry = (MapEntry *)(entryOffset + (u32)mapEntries);
                if (entry->state < entry->stateCount - 1) {
                    TransformAxis direction;
                    TransformAxis *out = &direction;
                    s32 x = nextGameRandom() % 128 - 64;
                    s32 y = nextGameRandom() % 128 - 64;
                    s32 z = nextGameRandom() % 128 - 64;
                    direction.x = x;
                    out->y = y;
                    out->z = z;
                    gteNormalizeVec16To16(&out->x, &out->x);
                    spawnEntity(ENTITY_DELAYED_CALLBACK, 150, spawnBattleVehicle, 8, player, 1,
                                  activeTileMap->spawnPoints[pointIndex].position.x,
                                  activeTileMap->spawnPoints[pointIndex].position.y,
                                  activeTileMap->spawnPoints[pointIndex].position.z,
                                  direction.x, direction.y, direction.z);
                }
            }
        }
        return;
    }

    if (player >= gBattleState.playerCount &&
        player < gBattleState.playerCount + gBattleState.additionalPlayers) {
        for (screen = 0; screen < gBattleState.viewportCount; ++screen) {
            queueHudMessage(screen, allyKilledText);
        }
    }
    if (!gBattleState.sharedLives) {
        lives = gBattleState.participants[viewport].lives;
        if (lives > 0) {
            announceLives(viewport, lives);
            --gBattleState.participants[viewport].lives;
            schedulePlayerRespawn(player);
        } else {
            queueHudMessage(viewport, noLivesLeftText);
            gBattleState.participants[viewport].eliminated = 1;
        }
    } else {
        s32 participant;
        lives = 0;
        donor = -1;
        for (participant = 0;
             participant < gBattleState.playerCount + gBattleState.additionalPlayers; ++participant) {
            s32 available = gBattleState.participants[participant].lives;
            lives = (u32)lives + available;
            if (available > 0 && participant != viewport && donor == -1) {
                donor = participant;
            }
        }
        if (lives > 0) {
            announceLives(viewport, lives);
            if (gBattleState.participants[viewport].lives > 0) {
                --gBattleState.participants[viewport].lives;
            } else {
                --gBattleState.participants[donor].lives;
            }
            schedulePlayerRespawn(player);
        } else {
            queueHudMessage(viewport, noLivesLeftText);
            gBattleState.participants[viewport].eliminated = 1;
        }
    }
}
