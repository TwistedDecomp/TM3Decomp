#include "gte_vector.h"
#include "vehicle_health.h"
#include "transform_basis.h"

extern void updateVehicleDrive(VehicleVitals *vehicle);

static inline void subtractVehiclePosition(TransformVector *out, const s32 *current, const s32 *previous) {
    s32 x = current[0];
    s32 y = current[1];
    s32 z = current[2];
    s32 oldX = previous[0];
    s32 oldY = previous[1];
    s32 oldZ = previous[2];
    x = (s32)((u32)x - oldX);
    y = (s32)((u32)y - oldY);
    z = (s32)((u32)z - oldZ);
    out->x = x;
    out->y = y;
    out->z = z;
}

void updateVehicleContactRecovery(VehicleVitals *vehicle) {
    union {
        TransformVector displacement;
        ModelVertex up;
    } work;
    s32 i, needsContactUpdate;

    if ((u32)vehicle->controls.gearIndex - VEHICLE_GEAR_FIRST < VEHICLE_GEAR_COUNT - VEHICLE_GEAR_FIRST) {
        if (vehicle->shiftInput >= 0x4CC && vehicle->controls.gearIndex < VEHICLE_GEAR_FOURTH) {
            ++vehicle->controls.gearIndex;
        }
        if (vehicle->shiftInput < 0x2CD && vehicle->controls.gearIndex >= VEHICLE_GEAR_SECOND) {
            --vehicle->controls.gearIndex;
        }
    }

    if (vehicle->recoveryTimer > 0) {
        if (--vehicle->recoveryTimer == 6) {
            rightOverturnedVehicle(vehicle);
        }
    } else if (vehicle->transform.m[4] < 0) {
        s32 contacts = (vehicle->contacts[7].hasContact >> 1) & 1;
        contacts += (vehicle->contacts[6].hasContact >> 1) & 1;
        contacts += (vehicle->contacts[5].hasContact >> 1) & 1;
        contacts += (vehicle->contacts[4].hasContact >> 1) & 1;
        if (contacts >= 3) {
            s32 squaredMotion;
            vehicle->invertedFrames = (s32)((u32)vehicle->invertedFrames + 1);
            subtractVehiclePosition(&work.displacement, vehicle->transform.t, vehicle->previousPosition);
            squaredMotion = gteVecLengthSq(&work.displacement.x);
            if (vehicle->invertedFrames >= 24 || squaredMotion <= 0) {
                vehicle->recoveryTimer = 12;
            }
        }
    } else {
        vehicle->invertedFrames = 0;
    }

    updateVehicleDrive(vehicle);
    updateVehicleWheels(vehicle);
    needsContactUpdate = 0;
    for (i = 0; i < 4; i++) {
        s32 projection = gteDotVec16(&vehicle->projectionLimits[i].left->x,
                                       &vehicle->projectionLimits[i].right->x);
        if (projection > vehicle->projectionLimits[i].maximum ||
            projection < vehicle->projectionLimits[i].minimum) {
            needsContactUpdate = 1;
            break;
        }
    }
    {
        ModelVertex *up = &work.up;
        s32 x = vehicle->transform.m[1];
        s32 y = vehicle->transform.m[4];
        s32 z = vehicle->transform.m[7];
        up->x = x;
        up->y = y;
        up->z = z;
        if (gteDotVec16(&vehicle->pairs[0].direction.x, &up->x) < 0) {
            needsContactUpdate = 1;
        }
    }

    if (needsContactUpdate) {
        updateVehicleContacts(vehicle);
    } else if (vehicle->contactTimer > 0) {
        --vehicle->contactTimer;
    }
}
