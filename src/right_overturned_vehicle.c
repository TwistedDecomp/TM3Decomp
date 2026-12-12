#include "psyq_matrix.h"
#include "vehicle_health.h"
#include "pivot_rotation.h"

void rightOverturnedVehicle(VehicleVitals *vehicle) {
    Matrix rotation;
    s16 axis[4];
    s16 *v = axis;
    s32 *pivot = vehicle->pivot;
    s32 x = vehicle->transform.m[2];
    s32 y = vehicle->transform.m[5];
    s32 z = vehicle->transform.m[8];

    axis[0] = x;
    v[1] = y;
    v[2] = z;
    buildPivotRotation(pivot, v, 0x800, &rotation);
    CompMatrix(&rotation, &vehicle->transform, &vehicle->transform);
    transformContactPoints(vehicle);
    resolveVehicleContactCollisions(vehicle);
}
