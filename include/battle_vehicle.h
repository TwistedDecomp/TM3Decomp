#ifndef TM3_BATTLE_VEHICLE_H
#define TM3_BATTLE_VEHICLE_H

#include "transform_basis.h"
#include "entity_spawn.h"

typedef struct {
    u8 field00[0x14];
    u16 group;
} RadarGroup;

typedef struct BattleVehicle {
    u8 field00[0x600];
    Matrix matrix;
    u8 field620[0x62C - 0x620];
    TransformVector position;
    u8 field638[0xD00 - 0x638];
    s8 mode;
    u8 fieldD01[0xD44 - 0xD01];
    RadarGroup *groupInfo;
    u8 fieldD48[0xF50 - 0xD48];
    s32 playerIndex, viewport;
    u8 fieldF58[0xFC8 - 0xF58];
    struct DriveSettings *driveSettings;
} BattleVehicle;

s32 isBattleVehicleRegistered(const void *vehicle);
void unregisterBattleVehicle(BattleVehicle *vehicle);
void registerBattleVehicle(BattleVehicle *vehicle);

#endif
