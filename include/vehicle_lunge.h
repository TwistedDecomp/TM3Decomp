#ifndef TM3_VEHICLE_LUNGE_H
#define TM3_VEHICLE_LUNGE_H

#include "vehicle_health.h"

typedef struct LungeHit {
    VehicleVitals *vehicle;
    struct LungeHit *next;
} LungeHit;

typedef struct {
    VehicleVitals vehicle;
    u8 reserved1008[0x1120 - sizeof(VehicleVitals)];
    s32 ticksRemaining, reverse;
    LungeHit *hits;
} LungingVehicle;

s32 applyLungeHit(VehicleVitals *target, LungingVehicle *attacker);

#endif
