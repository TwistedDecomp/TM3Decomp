#include "vehicle_health.h"
#include "ribbon_effect.h"

s32 applyRibbonContactDamage(VehicleVitals *vehicle, RibbonEffect *ribbon) {
    applyVehicleDamage(vehicle, (u8 *)ribbon->owner, ribbon->contactDamage, 0, 0);
    return 1;
}
