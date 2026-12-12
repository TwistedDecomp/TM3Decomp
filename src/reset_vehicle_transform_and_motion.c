#include "vehicle_health.h"

void resetVehicleTransformAndMotion(VehicleVitals *vehicle, const Matrix *transform) {
    s32 i, offset;

    vehicle->transform = *transform;
    transformContactPoints(vehicle);
    i = 0;
    offset = (u32)&((VehicleVitals *)0)->contacts;
    for (; i < 8; i++) {
        ContactPoint *point = (ContactPoint *)((u8 *)vehicle + offset);
        ModelVertex *previous = &point->previousPosition;
        ModelVertex *current = &point->transformed;
        s32 *velocity = point->velocity;
        s32 x, y, z;
        offset += sizeof(*point);
        x = current->x;
        y = current->y;
        z = current->z;
        previous->x = x;
        previous->y = y;
        previous->z = z;
        velocity[0] = 0;
        velocity[1] = 0;
        velocity[2] = 0;
    }
    for (i = 0; i < 4; i++) {
        vehicle->wheels[i].gearSpeed = 0;
        vehicle->wheels[i].angularVelocity = 0;
    }
}
