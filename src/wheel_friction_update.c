#include "gte_vector.h"
#include "contact_surface.h"
#include "wheel_friction.h"
#include "vehicle_health.h"
#include "vector_projection.h"
#include "rounded_multiply.h"

#define SET_S16(dest, vx, vy, vz) { \
    s16 *out = (dest); \
    s32 x = (vx), y = (vy), z = (vz); \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define COPY_S16(dest, src) { \
    const s16 *in = (src); \
    s16 *out = (dest); \
    s32 x = (src)[0], y = in[1], z = in[2]; \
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

/* Statement macro whose loop notes weight sideForce above forceDirection and
 * sideFraction during PsyQ GCC 2.8.1 global register allocation. */
#define SCALE_LATERAL_STEP(out, force, acceleration, scale) \
    do { \
        do { \
            (out) = multiplyShiftRounded((u32)(force) + (acceleration), (scale), 18); \
        } while (0); \
    } while (0)

static inline s32 absoluteValue(s32 value) {
    s32 mask = value >> 31;
    return (value ^ mask) - mask;
}

static inline s32 signOf(s32 value) {
    return (value > 0) - (value < 0);
}

void applyWheelContactFriction(VehicleVitals *vehicle, ContactPoint *point, s32 load, s16 *normal, s32 surface) {
    Vec3s longitudinalAxis;
    s16 lateral[4];
    s16 forceDirection[4];
    s16 slipDirection[4];
    s32 slipVelocity[3];
    s32 frictionForce[3];
    s32 tangentAcceleration[3];
    u32 driveTorque;
    s32 staticForce;
    s32 slidingForce;
    s32 longSlip;
    s32 sideSlip;
    s32 longFraction;
    s32 sideFraction;
    s32 driveAcceleration;
    s32 sideCorrection;
    s32 longCorrection;
    s16 surfaceAdjustment;
    s32 scaledTorque;
    s32 rimSpeed;
    s32 sideAcceleration;
    s32 slidingCoefficient;
    s32 longAcceleration;
    s32 staticCoefficient;
    s32 longForce;
    s32 sideForce;
    s32 fractionDiff;
    s32 scaledWheelSpeed;
    s32 gearIndex;
    s32 longExtra;
    s32 sideExtra;
    u32 remaining;
    const VehicleGear *gear;
    struct VehicleWheel *wheel;

    gearIndex = vehicle->controls.gearIndex;
    wheel = point->wheel;
    gear = &vehicle->gears[gearIndex];
    if (wheel->driven != 0) {
        if (gearIndex != VEHICLE_GEAR_DISCONNECTED) {
            wheel->torqueStepScale = (s32)wheel->torqueStepScaleByGear[gearIndex];
            scaledTorque = multiplyShiftRounded((u32)vehicle->driveTorque, gear->ratio, 0xC);
            driveTorque = scaledTorque - multiplyShiftRounded(gear->wheelSpeedCoefficient, wheel->angularVelocity, 0xC);
            wheel->gearSpeedRate = (s32)((multiplyShiftRounded(wheel->angularVelocity, gear->ratio, 0xC) - wheel->gearSpeed) * 0xC);
        } else {
            wheel->torqueStepScale = (s32)wheel->torqueStepScaleByGear[VEHICLE_GEAR_DISCONNECTED];
            scaledWheelSpeed = multiplyShiftRounded(vehicle->driveSettings->wheelScale, wheel->gearSpeed, 0xC);
            driveTorque = 0;
            wheel->gearSpeedRate = (s32)((u32)vehicle->driveTorque - scaledWheelSpeed);
        }
    } else {
        driveTorque = 0;
        wheel->torqueStepScale = (s32)wheel->torqueStepScaleByGear[VEHICLE_GEAR_DISCONNECTED];
    }

    if (wheel->useWheelDirection != 0) {
        staticCoefficient = steeredWheelStaticFriction[surface];
        slidingCoefficient = steeredWheelSlidingFriction[surface];
        COPY_S16(&longitudinalAxis.x, &wheel->direction.x);
    } else {
        staticCoefficient = fixedWheelStaticFriction[surface];
        slidingCoefficient = fixedWheelSlidingFriction[surface];
        SET_S16(&longitudinalAxis.x, vehicle->transform.m[2], vehicle->transform.m[5],
                vehicle->transform.m[8]);
    }

    surfaceAdjustment = vehicle->driveSettings->surfaceAdjustment;
    slidingCoefficient += surfaceAdjustment;
    staticCoefficient += surfaceAdjustment;
    slidingForce = slidingCoefficient * load;
    staticForce = staticCoefficient * load;

    removeVectorProjection(&longitudinalAxis, normal, &longitudinalAxis);
    gteNormalizeVec16To16(&longitudinalAxis.x, &longitudinalAxis.x);
    gteCrossVec16Q12(&longitudinalAxis.x, normal, lateral);

    rimSpeed = wheel->angularVelocity * wheel->radius;
    removeVectorProjection32(point->velocity, normal, slipVelocity);
    addScaledVec16To32(slipVelocity, &longitudinalAxis.x, rimSpeed, 0xC);
    point->tangentSpeed = normalizeVec32To16(slipVelocity, slipDirection);
    removeVectorProjection32(point->acceleration, normal, tangentAcceleration);

    if (wheel->angularVelocity) {
        driveTorque -= (u32)signOf(wheel->angularVelocity) * wheel->torqueLimit;
    } else {
        s32 torque;
        if (point->tangentSpeed > 0) {
            normalizeVec32To16(slipVelocity, forceDirection);
            scaleVec16To32(frictionForce, forceDirection, -slidingForce, 12);
        } else {
            s32 magnitude = normalizeVec32To16(tangentAcceleration, forceDirection);
            if (magnitude <= staticForce) {
                scaleVec16To32(frictionForce, forceDirection, -magnitude, 12);
            } else {
                scaleVec16To32(frictionForce, forceDirection, -slidingForce, 12);
            }
        }
        torque = driveTorque + dotVec32By16(frictionForce, &longitudinalAxis.x);
        if (wheel->torqueLimit >= absoluteValue(torque)) {
            wheel->torque = 0;
            applyContactFriction(point, normal, load, staticCoefficient, slidingCoefficient);
            return;
        }
        driveTorque -= (u32)signOf(torque) * wheel->torqueLimit;
    }

    if (point->tangentSpeed <= 0) {
        slidingForce = staticForce;
    }
    scaleVec16To32(frictionForce, slipDirection, -slidingForce, 0xC);

    longForce = dotVec32By16(frictionForce, &longitudinalAxis.x);
    longAcceleration = dotVec32By16(tangentAcceleration, &longitudinalAxis.x);
    longSlip = dotVec32By16(slipVelocity, &longitudinalAxis.x);
    longFraction = longitudinalWheelSlipFraction(longForce, longSlip, driveTorque, longAcceleration,
                                 point->accelerationScale, (s32)wheel->radius);

    sideForce = dotVec32By16(frictionForce, lateral);
    sideAcceleration = dotVec32By16(tangentAcceleration, lateral);
    sideSlip = dotVec32By16(slipVelocity, lateral);
    sideFraction = lateralWheelSlipFraction(sideForce, sideSlip, sideAcceleration, point->accelerationScale);

    if (sideFraction >= longFraction) {
        s32 scale, delta, slip;
        scale = multiplyShiftRounded(point->accelerationScale, longFraction, 18);
        SCALE_LATERAL_STEP(delta, sideForce, sideAcceleration, scale);
        slip = (u32)sideSlip + delta;
        sideCorrection = (u32)(-signOf(slip)) * slidingForce;
        longExtra = 0;
        sideExtra = lateralWheelSlipFraction(sideCorrection, slip, sideAcceleration, point->accelerationScale);
        if ((s32)((u32)longFraction + sideExtra) > 0x3FFFF) {
            sideFraction = 0x40000;
        } else {
            sideFraction = longFraction;
        }
    } else {
        s32 acceleration;
        s32 slip;
        longExtra = multiplyShiftRounded(point->accelerationScale, sideFraction, 18);
        acceleration = longitudinalWheelAcceleration(longForce, driveTorque, longAcceleration, wheel->radius);
        slip = (u32)longSlip + multiplyShiftRounded(acceleration, longExtra, 18);
        longCorrection = (u32)(-signOf(slip)) * slidingForce;
        sideExtra = 0;
        longFraction = sideFraction;
        longExtra = longitudinalWheelSlipFraction(longCorrection, slip, driveTorque, longAcceleration,
                                  point->accelerationScale, wheel->radius);
        if ((s32)((u32)sideFraction + longExtra) > 0x3FFFF) {
            longFraction = 0x40000;
        }
    }

    if ((longFraction > 0x3FFFF) || (sideFraction > 0x3FFFF)) {
        wheel->torque = driveTorque + (u32)longForce * wheel->radius;
        APPLY_FORCE(point->acceleration, +, frictionForce);
        return;
    }

    longAcceleration = multiplyShiftRounded((u32)longForce, (u32)longFraction, 0x12);
    if (longExtra != 0) {
        longAcceleration += multiplyShiftRounded((u32)longCorrection, (u32)longExtra, 0x12);
        longFraction += longExtra;
    }
    addScaledVec16To32(point->acceleration, &longitudinalAxis.x, longAcceleration, 0xC);
    wheel->torque = (s32)(longAcceleration * wheel->radius);

    sideAcceleration = multiplyShiftRounded((u32)sideForce, (u32)sideFraction, 0x12);
    if (sideExtra != 0) {
        sideAcceleration += multiplyShiftRounded((u32)sideCorrection, (u32)sideExtra, 0x12);
        sideFraction += sideExtra;
    }
    addScaledVec16To32(point->acceleration, lateral, sideAcceleration, 0xC);

    longAcceleration = -multiplyShiftRounded(driveTorque, (u32)(0x40000 / (s16)wheel->radius), 0x12);
    driveAcceleration = dotVec32By16(tangentAcceleration, &longitudinalAxis.x);
    addScaledVec16To32(tangentAcceleration, &longitudinalAxis.x, longAcceleration, 0xC);
    normalizeVec32To16(tangentAcceleration, forceDirection);
    scaleVec16To32(frictionForce, forceDirection, -staticForce, 0xC);

    longAcceleration = dotVec32By16(tangentAcceleration, &longitudinalAxis.x);
    longForce = dotVec32By16(frictionForce, &longitudinalAxis.x);
    sideAcceleration = dotVec32By16(tangentAcceleration, lateral);
    sideForce = dotVec32By16(frictionForce, lateral);

    if (absoluteValue(longAcceleration) / 3 > absoluteValue(longForce) ||
        absoluteValue(sideAcceleration) > absoluteValue(sideForce)) {
        s32 longTorque;
        normalizeVec32To16(tangentAcceleration, forceDirection);
        scaleVec16To32(frictionForce, forceDirection, -slidingForce, 0xC);
        longTorque = dotVec32By16(frictionForce, &longitudinalAxis.x) * wheel->radius;
        fractionDiff = longFraction - sideFraction;
        remaining = 0x40000 - (longFraction - (fractionDiff & (fractionDiff >> 0x1F)));
        wheel->torque = (s32)(wheel->torque + (driveTorque + multiplyShiftRounded(longTorque, remaining, 0x12)));
        addScaledVec32To32(point->acceleration, frictionForce, remaining, 0x12);
    } else {
        remaining = 0x40000 - longFraction;
        longForce = -longAcceleration / 3;
        addScaledVec16To32(point->acceleration, &longitudinalAxis.x,
                      multiplyShiftRounded((longAcceleration + longForce) - driveAcceleration, remaining, 0x12), 0xC);
        wheel->torque = (s32)(wheel->torque + multiplyShiftRounded(longForce * wheel->radius, remaining, 0x12));
        addScaledVec16To32(point->acceleration, lateral,
                      -multiplyShiftRounded((u32)sideAcceleration, 0x40000 - sideFraction, 0x12), 0xC);
    }
}
