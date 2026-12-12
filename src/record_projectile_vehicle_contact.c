#include "vehicle_collision.h"

s32 recordProjectileVehicleContact(VehicleVitals *vehicle, VehicleContact *contact) {
    s32 x, y, z;
    s32 *src;

    if (contact->initialContactRadius != 0) {
        if (contact->owner == vehicle) {
            if (contact->age < 0x10) {
                goto done;
            }
        }
        contact->hitVehicle = vehicle;
        src = vehicle->transform.t;

        x = vehicle->transform.t[0];
        y = src[1];
        z = src[2];
        contact->hitPosition[0] = x;
        {
            s32 *dst = contact->hitPosition;

            dst[1] = y;
            dst[2] = z;
        }
    done:
        return 1;
    }
    return testContactAgainstVehicle(vehicle, contact);
}
