#include "tracked_sound.h"
#include "vehicle_drill.h"

/* Variant 0 (AUGER): activate 60-tick drill state driven by updateVehicleDrill. */
void activateVehicleDrill(DrillVehicle *vehicle) {
    vehicle->drillTicks = 60;
    vehicle->drillTarget = 0;
    if (vehicle->drillEffect == 0) {
        vehicle->drillEffect = spawnEntity(ENTITY_TRACKED_SOUND, vehicle->vitals.driveSettings->firstSoundSample,
                    SOUND_WITH_OWNER | SOUND_WITH_PITCH,
                                            vehicle, 0x600);
    }
}
