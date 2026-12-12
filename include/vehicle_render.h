#ifndef TM3_VEHICLE_RENDER_H
#define TM3_VEHICLE_RENDER_H

#include "vehicle_health.h"
#include "effect_position.h"

typedef struct RenderVehicle {
    VehicleVitals base;
    u8 reserved1008[4];
    s16 machineGunSide, machineGunCooldown;
    struct {
        EffectPosition position;
        s16 visible;
    } muzzleFlash;
    u8 reserved1018[0x1118 - 0x1018];
    struct TrackedSound *driveSound;
    u8 reserved111C[4];
    union {
        s32 rotationAngle;
        struct { s32 selection, ticks; } outlaw;
        struct { s32 rotationAngle, selection, ticks; } sweetTooth;
    } partAnimation;
    u8 reserved112C[0x1134 - 0x112C];
} RenderVehicle;

extern VehiclePartHandler augerPartMatrix, axelPartMatrix, firestarterPartMatrix, grimmPartMatrix,
                          minionPartMatrix, outlawPartMatrix, sweetToothPartMatrix, darksidePartMatrix;

void loadVehicleModel(RenderVehicle *vehicle);

typedef void DrawVehicleParts(u8 *order, u32 *entry, u8 **cursor, u8 *limit,
                              RenderVehicle *vehicle, s32 level);

extern DrawVehicleParts drawVehicleParts, drawVehicleIceShell, drawVehicleOverlay;

#endif
