#include "gte_vector.h"
#include "psyq_matrix.h"
#include "contact_surface.h"
#include "rounded_multiply.h"
#include "vehicle_health.h"
#include "map_effect.h"
#include "vector_projection.h"
#include "hud_message_queue.h"
#include "gte_trig_tables.h"

extern const char noGroundedWheelsText[], oneGroundedWheelText[], groundedWheelsFormat[], turboDepletedText[];
extern void triggerPlayerRumble(s32 viewport, s32 preset);
extern void applyWheelContactFriction(VehicleVitals *vehicle, ContactPoint *point, s32 load, s16 *normal, s32 surface);

#define SET_S16(dest, vx, vy, vz) { \
    s16 *out = (dest); \
    s32 x = (vx), y = (vy), z = (vz); \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define COPY_S32_TO_S16(dest, src) { \
    s16 *out = (dest); \
    const s32 *in = (src); \
    s32 x = (src)[0], y = in[1], z = in[2]; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define COPY_S16(dest, src) { \
    s16 *out = (dest); \
    const s16 *in = (src); \
    s32 x = (src)[0], y = in[1], z = in[2]; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define DIFFERENCE(dest, right, left) { \
    const s32 *rhs = (right); \
    const s32 *lhs = (left); \
    s32 *out = (dest); \
    s32 x = (right)[0], y = rhs[1], z = rhs[2]; \
    s32 lx = (left)[0], ly = lhs[1], lz = lhs[2]; \
    x = (u32)x - lx; \
    y = (u32)y - ly; \
    z = (u32)z - lz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define APPLY_FORCE(dest, op, force) { \
    s32 *out = (dest); \
    s32 x = (dest)[0], y = out[1], z = out[2]; \
    const s32 *delta = (force); \
    s32 fx = (force)[0], fy = delta[1], fz = delta[2]; \
    x = (u32)x op fx; \
    y = (u32)y op fy; \
    z = (u32)z op fz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

/*
 * Update wheel torque limits, steering direction, drive torque, special jump
 * or turbo boosts, suspension springs, and per-contact friction forces.
 */
void updateVehicleDrive(VehicleVitals *vehicle) {
    s16 local[4];
    s32 world[3];
    s32 delta[3];
    s16 down[4];
    s32 steering, throttle, angle;
    TrigSample heading;
    s32 sine;
    ContactPoint *point;

    if (vehicle->controls.rearBrakeHeld == 0) {
        s32 limit = (u32)vehicle->driveSettings->baseBrakeTorque +
                    ((s32)((u32)vehicle->driveSettings->brakeTorqueRange * vehicle->controls.brakeInput * 4 + 32) >> 6);
        vehicle->wheelTorqueLimit = limit;
        vehicle->wheels[3].torqueLimit = limit;
        vehicle->wheels[2].torqueLimit = limit;
        vehicle->wheels[1].torqueLimit = limit;
        vehicle->wheels[0].torqueLimit = limit;
    } else {
        s32 limit;
        vehicle->wheels[3].angularVelocity = 0;
        vehicle->wheels[2].angularVelocity = 0;
        limit = (u32)vehicle->driveSettings->baseBrakeTorque + vehicle->driveSettings->brakeTorqueRange;
        vehicle->wheels[3].torqueLimit = limit;
        vehicle->wheels[2].torqueLimit = limit;
    }

    steering = vehicle->controls.steeringInput;
    throttle = vehicle->controls.throttleInput;
    angle = (s32)((u32)steering * 0x998000 + 0x20000) >> 18;
    if (steering && !throttle && (vehicle->contacts[0].hasContact & 1) &&
        (vehicle->contacts[1].hasContact & 1) && (vehicle->contacts[2].hasContact & 1) &&
        (vehicle->contacts[3].hasContact & 1)) {
        DIFFERENCE(delta, vehicle->transform.t, vehicle->previousPosition);
        if (gteVecLengthSq(delta) < 65)
            throttle = 5;
    }

    vehicle->wheels[1].steeringAngle = angle;
    vehicle->wheels[0].steeringAngle = angle;
    if (angle >= 0) {
        heading = rcossin_tbl[angle];
        sine = -heading.part.sine;
    } else {
        heading = rcossin_tbl[-angle];
        sine = heading.part.sine;
    }
    heading.packed >>= 16;
    SET_S16(local, -sine, 0, heading.packed);
    ApplyMatrix(&vehicle->transform, (const TransformAxis *)local, (GteVector *)world);
    COPY_S32_TO_S16(&vehicle->wheels[0].direction.x, world);
    COPY_S16(&vehicle->wheels[1].direction.x, &vehicle->wheels[0].direction.x);

    vehicle->driveTorque = (u32)vehicle->driveSettings->baseTorque +
        ((s32)(((u32)vehicle->targetTorque - vehicle->driveSettings->baseTorque) * throttle * 4 + 32) >> 6);

    if (vehicle->controls.specialAction == ACTION_JUMP) {
        s32 count = (vehicle->contacts[0].hasContact & 1) + (vehicle->contacts[1].hasContact & 1) +
                    (vehicle->contacts[2].hasContact & 1) + (vehicle->contacts[3].hasContact & 1);
        if (count < 3) {
            if (count == 0) {
                queueHudMessage(vehicle->viewport, noGroundedWheelsText);
            } else {
                s32 i;
                count = 0;
                for (i = 0; i < 4; i++) {
                    if (vehicle->wheels[i].modelPart != 0)
                        count++;
                }
                count /= 2;
                if (count == 1)
                    queueHudMessage(vehicle->viewport, oneGroundedWheelText);
                else
                    queueHudMessage(vehicle->viewport, groundedWheelsFormat, count);
            }
        } else {
            s32 i;
            SET_S16(down, -vehicle->transform.m[1], -vehicle->transform.m[4], -vehicle->transform.m[7]);
            for (i = 0; i < 8; i++)
                addScaledVec16To32(vehicle->contacts[i].acceleration, down, (u32)vehicle->contacts[i].mass * 0x8FC0, 12);
            if (vehicle->mode == 1)
                triggerPlayerRumble(vehicle->viewport, 0x13);
        }
    }

    if (vehicle->controls.turboActive && vehicle->turboEnergy > 0) {
        if (vehicle->mode == 1)
            vehicle->turboEnergy -= 20;
        if (vehicle->turboEnergy < 0) {
            vehicle->turboEnergy = 0;
            queueHudMessage(vehicle->viewport, turboDepletedText);
        } else {
            extinguishVehicleBurnEffect(vehicle);
            vehicle->driveTorque = multiplyShiftRounded(vehicle->targetTorque, vehicle->driveSettings->turboScale, 12);
            if (vehicle->mode == 1)
                triggerPlayerRumble(vehicle->viewport, 0x14);
        }
    }

    applyVehicleContactSprings(vehicle);
    for (point = vehicle->contacts; point < vehicle->contactsEnd; ++point) {
        s32 load;

        point->acceleration[1] += (u32)point->gravityForce;
        APPLY_FORCE(point->acceleration, +, point->impulse);
        if (point->hasContact) {
            s32 drag = contactVelocityDrag[mapMaterials[point->surface].surfaceKind];
            if (drag)
                addScaledVec32To32(point->acceleration, point->velocity, 0u - drag, 12);
        }
        load = dotVec32By16(point->acceleration, point->direction);
        if (load > 0)
            load = 0;
        else
            load = -((s32)((u32)load + 0x800) >> 12);
        if (point->hasContact & 2) {
            applyContactFriction(point, point->direction, load,
                                 bodyStaticFriction[mapMaterials[point->surface].surfaceKind],
                                 bodySlidingFriction[mapMaterials[point->surface].surfaceKind]);
            load = 0;
            SET_S16(point->direction, 0, 0, 0);
        }
        if (point->wheel)
            applyWheelContactFriction(vehicle, point, load, point->direction, mapMaterials[point->surface].surfaceKind);
    }
}
