#include "battle_vehicle.h"
#include "vehicle_health.h"

/* Rear fire mirrors the right and forward columns of the launch transform. */
BattleVehicle *prepareWeaponAimTarget(s32 mode, u8 *owner, Matrix *dst) {
    VehicleVitals *vehicle = (VehicleVitals *)owner;
    BattleVehicle *target = vehicle->currentTarget;
    Matrix *src;

    if (mode == 1) {
        src = &vehicle->transform;
        dst->m[0] = -vehicle->transform.m[0];

        dst->m[3] = -src->m[3];
        dst->m[6] = -src->m[6];
        dst->m[1] = src->m[1];
        dst->m[4] = src->m[4];
        dst->m[7] = src->m[7];
        dst->m[2] = -src->m[2];
        dst->m[5] = -src->m[5];
        dst->m[8] = -src->m[8];
        dst->t[0] = src->t[0];
        dst->t[1] = src->t[1];
        dst->t[2] = src->t[2];

        if (vehicle->mode != mode) {
            goto useCachedOrSelect;
        }
        target = selectVehicleAimTarget((BattleVehicle *)vehicle, dst);
    } else {
        *dst = vehicle->transform;
    }

    if (vehicle->mode == 1) {
        goto done;
    }
useCachedOrSelect:
    if (target != 0) {
        goto done;
    }
    target = selectVehicleAimTarget((BattleVehicle *)vehicle, dst);
    if (target->mode == 2) {
        target = 0;
    }
done:
    return target;
}
