#include "vehicle_pair_contact.h"
#include "cheat_codes.h"
#include "contact_surface.h"
#include "rounded_multiply.h"
#include "physics_gravity.h"
#include "vehicle_health.h"
/* Small data defined with the vehicle physics tables. */
s32 vehiclePhysicsNeedsInit = 1;
/* ASPSX uses these common declarations for the four GP-relative stores.
 * vehicle_pair_collision.c supplies the linked zero storage. */
s32 collisionNormalDampingQ12;
s32 collisionTangentDampingQ12;
s32 gravityAcceleration;
s32 collisionPenetrationScale;


/*
 * Prepare a vehicle's physics state. The first call fills the shared tuning
 * tables (the flag is cleared at the top of that block); when option 0x16 is
 * set every table row is replaced by row 6. Then the contact masses, the
 * starting position and a rotation about the vertical axis are set, each wheel
 * is given its contact point, and the torque per wheel is derived from the
 * drive settings: all four wheels driven for axle 0, the first pair for 1 and
 * the second pair for -1. Other axle values leave the wheels undriven.
 */
void initializeVehiclePhysics(VehicleVitals *vehicle, const s16 *position, const s16 *orientation) {
    u32 index;
    s32 wheel;

    if (vehiclePhysicsNeedsInit != 0) {
        vehiclePhysicsNeedsInit = 0;
        gravityAcceleration = 0x760;
        collisionPenetrationScale = 0x10000;
        collisionNormalDampingQ12 = 0x100;
        collisionTangentDampingQ12 = 0x666;
        steeredWheelStaticFriction[0] = 0x7C00;
        steeredWheelStaticFriction[1] = 0x7C00;
        steeredWheelStaticFriction[2] = 0x3000;
        steeredWheelStaticFriction[3] = 0x3000;
        steeredWheelStaticFriction[4] = 0x3000;
        steeredWheelStaticFriction[5] = 0x3000;
        steeredWheelStaticFriction[6] = 0x1800;
        steeredWheelStaticFriction[7] = 0;
        steeredWheelStaticFriction[8] = 0x3000;
        steeredWheelSlidingFriction[0] = 0x2000;
        steeredWheelSlidingFriction[1] = 0x2000;
        steeredWheelSlidingFriction[2] = 0x1800;
        steeredWheelSlidingFriction[3] = 0x1800;
        steeredWheelSlidingFriction[4] = 0x1800;
        steeredWheelSlidingFriction[5] = 0x1800;
        steeredWheelSlidingFriction[6] = 0x800;
        steeredWheelSlidingFriction[7] = 0;
        steeredWheelSlidingFriction[8] = 0x1800;
        fixedWheelStaticFriction[0] = 0x7800;
        fixedWheelStaticFriction[1] = 0x7800;
        fixedWheelStaticFriction[2] = 0x3000;
        fixedWheelStaticFriction[3] = 0x3000;
        fixedWheelStaticFriction[4] = 0x3000;
        fixedWheelStaticFriction[5] = 0x3000;
        fixedWheelStaticFriction[6] = 0x1800;
        fixedWheelStaticFriction[7] = 0;
        fixedWheelStaticFriction[8] = 0x3000;
        fixedWheelSlidingFriction[0] = 0x2000;
        fixedWheelSlidingFriction[1] = 0x2000;
        fixedWheelSlidingFriction[2] = 0x1800;
        fixedWheelSlidingFriction[3] = 0x1800;
        fixedWheelSlidingFriction[4] = 0x1800;
        fixedWheelSlidingFriction[5] = 0x1800;
        fixedWheelSlidingFriction[6] = 0x800;
        fixedWheelSlidingFriction[7] = 0;
        fixedWheelSlidingFriction[8] = 0x1800;
        bodyStaticFriction[0] = 0xC00;
        bodyStaticFriction[1] = 0xC00;
        bodyStaticFriction[2] = 0xC00;
        bodyStaticFriction[3] = 0xC00;
        bodyStaticFriction[4] = 0xC00;
        bodyStaticFriction[5] = 0xC00;
        bodyStaticFriction[6] = 0xC00;
        bodyStaticFriction[7] = 0;
        bodyStaticFriction[8] = 0xC00;
        bodySlidingFriction[0] = 0x600;
        bodySlidingFriction[1] = 0x600;
        bodySlidingFriction[2] = 0x600;
        bodySlidingFriction[3] = 0x600;
        bodySlidingFriction[4] = 0x600;
        bodySlidingFriction[5] = 0x600;
        bodySlidingFriction[6] = 0x600;
        bodySlidingFriction[7] = 0;
        bodySlidingFriction[8] = 0x600;
        contactVelocityDrag[0] = 0;
        contactVelocityDrag[1] = 0;
        contactVelocityDrag[2] = 0;
        contactVelocityDrag[3] = 0x30;
        contactVelocityDrag[4] = 0x30;
        contactVelocityDrag[5] = 0;
        contactVelocityDrag[6] = 0;
        contactVelocityDrag[7] = 0;
        contactVelocityDrag[8] = 0;
    }
    if (isCheatEnabled(CHEAT_MATERIAL_SIX_FRICTION)) {
        for (index = 0; index < 9; ++index) {
            steeredWheelStaticFriction[index] = steeredWheelStaticFriction[6];
            steeredWheelSlidingFriction[index] = steeredWheelSlidingFriction[6];
            fixedWheelStaticFriction[index] = fixedWheelStaticFriction[6];
            fixedWheelSlidingFriction[index] = fixedWheelSlidingFriction[6];
            bodyStaticFriction[index] = bodyStaticFriction[6];
            bodySlidingFriction[index] = bodySlidingFriction[6];
            contactVelocityDrag[index] = contactVelocityDrag[6];
        }
    }
    vehicle->contacts[0].mass = vehicle->driveSettings->wheelContactMass;
    vehicle->contacts[1].mass = vehicle->driveSettings->wheelContactMass;
    vehicle->contacts[2].mass = vehicle->driveSettings->wheelContactMass;
    vehicle->contacts[3].mass = vehicle->driveSettings->wheelContactMass;
    vehicle->contacts[7].mass = vehicle->driveSettings->bodyContactMass;
    vehicle->contacts[6].mass = vehicle->driveSettings->bodyContactMass;
    vehicle->contacts[5].mass = vehicle->driveSettings->bodyContactMass;
    vehicle->contacts[4].mass = vehicle->driveSettings->bodyContactMass;
    if (position) {
        vehicle->transform.t[0] = position[0];
        vehicle->transform.t[1] = position[1];
        vehicle->transform.t[2] = position[2];
        vehicle->previousPosition[1] = vehicle->transform.t[1];
        vehicle->previousPosition[0] = vehicle->transform.t[0];
        vehicle->previousPosition[2] = vehicle->transform.t[2];
    }
    if (orientation) {
        /* Written column by column, as retail's read order shows. */
        vehicle->transform.m[0] = orientation[2];
        vehicle->transform.m[3] = 0;
        vehicle->transform.m[6] = -orientation[0];
        vehicle->transform.m[1] = 0;
        vehicle->transform.m[4] = 0x1000;
        vehicle->transform.m[7] = 0;
        vehicle->transform.m[2] = orientation[0];
        vehicle->transform.m[5] = 0;
        vehicle->transform.m[8] = orientation[2];
    }
    for (wheel = 0; wheel < 4; ++wheel) {
        vehicle->wheels[wheel].contact = &vehicle->contacts[wheel];
        if ((u32)wheel < 2) {
            vehicle->wheels[wheel].useWheelDirection = 1;
        }
    }
    vehicle->lastWheel = &vehicle->wheels[3];
    vehicle->targetTorque = vehicle->driveSettings->initialTorque;
    vehicle->driveFactor = 4;
    vehicle->torquePerWheel = 0x40000000 / vehicle->driveSettings->wheelScale;
    vehicle->torquePerWheel = (0x40000000 / multiplyShiftRounded(vehicle->targetTorque, vehicle->torquePerWheel, 18)) / 2;
    switch (vehicle->driveSettings->driveAxle) {
    case 0:
        vehicle->wheels[0].driven = 1;
        vehicle->wheels[1].driven = 1;
        vehicle->wheels[2].driven = 1;
        vehicle->wheels[3].driven = 1;
        vehicle->driveFactor /= 4;
        vehicle->torquePerWheel /= 4;
        break;
    case 1:
        vehicle->wheels[0].driven = 1;
        vehicle->wheels[1].driven = 1;
        vehicle->wheels[2].driven = 0;
        vehicle->wheels[3].driven = 0;
        vehicle->driveFactor /= 2;
        vehicle->torquePerWheel /= 2;
        break;
    case -1:
        vehicle->wheels[0].driven = 0;
        vehicle->wheels[1].driven = 0;
        vehicle->wheels[2].driven = 1;
        vehicle->wheels[3].driven = 1;
        vehicle->driveFactor /= 2;
        vehicle->torquePerWheel /= 2;
        break;
    }
}
