#ifndef TM3_VEHICLE_DRILL_H
#define TM3_VEHICLE_DRILL_H

#include "entity_spawn.h"
#include "vehicle_health.h"

typedef struct DrillVehicle {
    VehicleVitals vitals;
    u8 reserved1008[0x1120 - sizeof(VehicleVitals)];
    s32 drillAngle;
    s32 drillSpeed;
    s32 drillTicks;
    VehicleVitals *drillTarget;
    struct Entity *drillEffect;
} DrillVehicle;

s32 tryAcquireDrillTarget(VehicleVitals *other, DrillVehicle *drill);
void activateVehicleDrill(DrillVehicle *vehicle);
void updateVehicleDrill(DrillVehicle *vehicle);

#endif
