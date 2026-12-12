#ifndef TM3_VEHICLE_SPAWN_H
#define TM3_VEHICLE_SPAWN_H

#include "common.h"

void spawnCampaignRoster(void);
void spawnEliminationRoster(void);
void spawnInitialBattleRoster(void);
void spawnBattleVehicle(s32 player, s32 usePosition, s32 x, s32 y, s32 z,
                       s32 dx, s32 dy, s32 dz);

void handleBattleVehicleRespawn(s32 player, s32 viewport);

#endif
