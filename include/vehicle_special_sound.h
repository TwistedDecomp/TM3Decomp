#ifndef TM3_VEHICLE_SPECIAL_SOUND_H
#define TM3_VEHICLE_SPECIAL_SOUND_H

#include "entity_dispatch.h"
#include "tracked_sound.h"
#include "vehicle_health.h"

static inline struct Entity *spawnVehicleSpecialSound(VehicleVitals *vehicle, s32 pitch) {
    return spawnEntity(ENTITY_TRACKED_SOUND, vehicle->driveSettings->firstSoundSample,
                       SOUND_WITH_OWNER | SOUND_WITH_PITCH, vehicle, pitch);
}

#endif
