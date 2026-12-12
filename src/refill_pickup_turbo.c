#include "pickup.h"
#include "vehicle_health.h"

s32 refillPickupTurbo(u8 *entity, Pickup *pickup) {
    VehicleVitals *vehicle = (VehicleVitals *)entity;
    vehicle->turboEnergy = vehicle->maxTurboEnergy;
    return 1;
}
