#include "map_collision.h"
#include "game_random.h"
#include "link_state.h"
#include "octagonal_distance.h"
#include "vehicle_spawn.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "entity_storage.h"
#include "tile_map.h"

static inline void subtractAxes(TransformAxis *out, const TransformAxis *from,
                                const TransformAxis *to) {
    s32 x = from->x, y = from->y, z = from->z;
    s32 px = to->x, py = to->y, pz = to->z;
    x -= px;
    y -= py;
    z -= pz;
    out->x = x;
    out->y = y;
    out->z = z;
}

void spawnBattleVehicle(s32 player, s32 usePosition, s32 x, s32 y, s32 z,
                       s32 dx, s32 dy, s32 dz) {
    TransformAxis position, direction;
    s32 mode;
    s32 slot, bestDistance, i;
    s32 characterSlot;

    if (gBattleState.playbackMode == 1) {
        mode = 2;
    } else {
        s32 players = gBattleState.playerCount;
        if ((!gBattleState.eliminationMode && player < players + gBattleState.additionalPlayers) ||
            (gBattleState.eliminationMode && player < players)) {
            mode = player < gBattleState.playerCount;
        } else {
            mode = 2;
        }
    }
    if (usePosition) {
        TransformAxis *out = &position;
        position.x = x;
        out->y = y;
        out->z = z;
        out = &direction;
        direction.x = dx;
        out->y = dy;
        out->z = dz;
    } else {
        VehicleSpawnPoint *point;
        if (!gBattleState.vehicleCount) {
            do {
                slot = nextGameRandom() % 64;
            } while (!activeTileMap->vehicleSpawns[slot].position.x &&
                     !activeTileMap->vehicleSpawns[slot].position.z);
        } else {
            s32 j;
            slot = 0;
            bestDistance = 0;
            for (i = 0; i < 64; ++i) {
                s32 nearest;
                if (!activeTileMap->vehicleSpawns[i].position.x &&
                    !activeTileMap->vehicleSpawns[i].position.z) {
                    continue;
                }
                nearest = 0x7fffffff;
                for (j = 0; j < gBattleState.vehicleCount; ++j) {
                    EntityHeader *header = entityHeaderFromPayload(gBattleState.vehicles[j]);
                    s32 distance;
                    TransformAxis *delta = &position;
                    s16 *world = header->position;
                    s32 x = world[0], y = world[1], z = world[2];
                    position.x = x;
                    delta->y = y;
                    delta->z = z;
                    point = &activeTileMap->vehicleSpawns[i];
                    subtractAxes(delta, &position, &point->position);
                    distance = approximateDistance3D(position.x, position.y, position.z);
                    if (distance < nearest) {
                        nearest = distance;
                    }
                }
                if (nearest > bestDistance) {
                    bestDistance = nearest;
                    slot = i;
                }
            }
        }
        position.x = activeTileMap->vehicleSpawns[slot].position.x;
        position.z = activeTileMap->vehicleSpawns[slot].position.z;
        position.y = findMapGroundHeight(position.x, position.z) - 96;
        {
            TransformAxis *out = &direction;
            s32 x = activeTileMap->vehicleSpawns[slot].direction.x,
                z = activeTileMap->vehicleSpawns[slot].direction.z;
            direction.x = x;
            out->y = 0;
            out->z = z;
        }
    }

    if (gBattleState.linked && getLinkRole() == LINK_CLIENT && player < gBattleState.playerCount) {
        if (player + gBattleState.viewportCount < gBattleState.playerCount) {
            characterSlot = player + gBattleState.viewportCount;
        } else {
            characterSlot = player - gBattleState.linked;
        }
    } else {
        characterSlot = player;
    }
    spawnEntity(ENTITY_VEHICLE, gBattleState.characters[characterSlot], player, characterSlot, mode,
                  &position, &direction);
}
