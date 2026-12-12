#include "psyq_matrix.h"
#include "vehicle_health.h"

void getVehicleWeaponMountPosition(u8 *owner, s32 index, void *position) {
    VehicleVitals *vehicle = (VehicleVitals *)owner;
    u16 *point = position;
    ApplyMatrixSV(&vehicle->transform, &vehicle->model.lists[0]->weaponMounts[index], position);
    point[0] += (u16)vehicle->transform.t[0];
    point[1] += (u16)vehicle->transform.t[1];
    point[2] += (u16)vehicle->transform.t[2];
}
