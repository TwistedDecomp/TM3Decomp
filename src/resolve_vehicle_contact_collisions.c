#include "map_effect.h"
#include "vehicle_health.h"

extern const char contactFallDeathText[];

void resolveVehicleContactCollisions(VehicleVitals *vehicle) {
    const u32 surfaceOffset = (u32)&((VehicleVitals *)0)->contacts[0].surface;
    s32 i = 0;
    s32 fallSurface = 7;
    const char *message = contactFallDeathText;
    u8 *cursor = (u8 *)vehicle;
    s32 offset = (u32)&((VehicleVitals *)0)->contacts;

    do {
        resolveContactPointCollision((ContactPoint *)((u8 *)vehicle + offset));
        if (mapMaterials[cursor[surfaceOffset]].surfaceKind == fallSurface) {
            applyVehicleDamage(vehicle, 0, vehicle->health, 0, message);
            return;
        }
        cursor += sizeof(ContactPoint);
        i++;
        offset += sizeof(ContactPoint);
    } while (i < 8);
}
