#ifndef TM3_VEHICLE_COLLISION_HISTORY_H
#define TM3_VEHICLE_COLLISION_HISTORY_H

#include "vehicle_health.h"

typedef struct VehicleCollisionRecord {
    VehicleVitals *other;
    s32 lastContactFrame;
    struct VehicleCollisionRecord *next;
} VehicleCollisionRecord;

typedef struct {
    VehicleVitals vehicle;
    u8 reserved1008[0x111C - sizeof(VehicleVitals)];
    VehicleCollisionRecord *collisions;
} VehicleCollisionHistory;

#endif
