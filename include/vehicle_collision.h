#ifndef TM3_VEHICLE_COLLISION_H
#define TM3_VEHICLE_COLLISION_H

#include "vehicle_health.h"

typedef struct {
    MapVertex start, end;
    MapVertex velocity;
    VehicleVitals *ignoredVehicle;
    char sourceName[16];
    const char *weaponName;
    u8 reserved30[0x44 - 0x30];
    s32 terrainMaterial;
    u8 reserved48[0x58 - 0x48];
    VehicleVitals *hitVehicle;
    s32 hitPosition[3];
    u16 damage, initialContactRadius;
    u8 reserved6C[4];
    u16 speedLimit, reserved72;
    Matrix transform;
    u32 age;
    u8 reserved98[8];
    VehicleVitals *owner;
} VehicleContact;

s32 testContactAgainstVehicle(VehicleVitals *vehicle, VehicleContact *contact);

#endif
