#ifndef TM3_BULLET_FLIGHT_H
#define TM3_BULLET_FLIGHT_H

#include "entity_storage.h"
#include "vehicle_health.h"

typedef union {
    u32 words[2];
    char text[8];
} BulletNamePrefix;

typedef struct {
    EffectPosition start;
    s16 pad06;
    EffectPosition end;
    s16 pad0E;
    EffectPosition velocity;
    s16 pad16;
    VehicleVitals *source;
    union {
        char text[16];
        BulletNamePrefix prefix;
    } sourceName;
    const char *weaponName;
    MapCollisionHit terrain;
    s32 terrainHit, stopAtTerrain;
    VehicleVitals *hitVehicle;
    s32 hitPosition[3];
} BulletFlight;

s32 initializeBulletFlightArgs(BulletFlight *shot, ...);
s32 initializeBullet(BulletFlight *shot, char *arguments);

s32 advanceBulletFlight(BulletFlight *shot, struct Entity *boundsEntity, s32 terrainDamage,
                        s32 vehicleDamage);

#endif
