#include "scaled_position.h"
#include "rounded_multiply.h"
#include "physics_gravity.h"
#include "vehicle_health.h"
#include "entity_storage.h"
#include "gte_square.h"
#include "gte_sqrt.h"

extern void computePartModelBounds(PartModel *model, ModelPoint *minimum, ModelPoint *maximum);

extern s32 vehicleWheelModelParts[4];
extern u8 vehicleContactFaceCorners[6][4];
extern u8 vehicleContactPairs[28][2];
extern u8 projectionLimitPairs[4][2];
s32 gravityAcceleration;

#define SET_S16(dest, vx, vy, vz) { \
    s16 *out = (dest); \
    s32 x = (vx), y = (vy), z = (vz); \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define SET_S32(dest, vx, vy, vz) { \
    s32 *out = (dest); \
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

#define COPY_S16_TO_S32(dest, src) { \
    const s16 *in = (src); \
    s32 *out = (dest); \
    s32 x = (src)[0], y = in[1], z = in[2]; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define ADD_WEIGHTED_CORNER(sum, corner, weight) { \
    s32 *out = (sum)->component; \
    s32 x = (u32)(corner)->x * (weight); \
    s32 y = (u32)(corner)->y * (weight); \
    s32 z = (u32)(corner)->z * (weight); \
    s32 sx = (sum)->component[0]; \
    s32 sy = out[1]; \
    s32 sz = out[2]; \
    sx = (u32)sx + x; \
    sy = (u32)sy + y; \
    sz = (u32)sz + z; \
    (sum)->component[0] = sx; \
    out[1] = sy; \
    out[2] = sz; \
}

#define STORE_WEIGHTED_CENTER(center, sum, weight) { \
    s32 x = (sum)[0] / (weight); \
    s32 y = (sum)[1] / (weight); \
    s32 z = (sum)[2] / (weight); \
    s16 *out = &(center).x; \
    out[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

static inline s32 roundedHalfRoot(s32 q12) {
    s32 rounded = ((u32)q12 << 11) + 0x800;
    return sqrtQ12(rounded >> 12, 12);
}

static inline s32 adjustedBound(s16 extent, s16 adjustment) {
    return ((extent * (adjustment + 0x1000)) / 2 + 0x800) >> 12;
}

ContactProjectionLimit *setupVehicleContacts(VehicleVitals *vehicle, s32 rebuild) {
    s16 up[3];
    GteVector boundsSize;
    GteVector weightedSum;
    s32 delta[3];
    s32 i, j, k, m;

    measureVehicleWheelPart(&vehicle->model, 0, &vehicle->wheels[0].radius, &vehicle->wheels[0].width);
    measureVehicleWheelPart(&vehicle->model, 3, &vehicle->wheels[2].radius, &vehicle->wheels[2].width);
    measureVehicleWheelPart(&vehicle->model, 1, &vehicle->wheels[1].radius, &vehicle->wheels[1].width);
    measureVehicleWheelPart(&vehicle->model, 2, &vehicle->wheels[3].radius, &vehicle->wheels[3].width);

    if (!vehicle->wheels[0].radius) vehicle->wheels[0].radius = vehicle->wheels[1].radius;
    if (!vehicle->wheels[1].radius) vehicle->wheels[1].radius = vehicle->wheels[0].radius;
    if (!vehicle->wheels[3].radius) vehicle->wheels[3].radius = vehicle->wheels[2].radius;
    if (!vehicle->wheels[2].radius) vehicle->wheels[2].radius = vehicle->wheels[3].radius;
    if (!vehicle->wheels[0].radius) {
        if (!vehicle->wheels[3].radius) {
            vehicle->wheels[0].radius = vehicle->wheels[2].radius;
            vehicle->wheels[1].radius = vehicle->wheels[2].radius;
        } else {
            vehicle->wheels[0].radius = vehicle->wheels[3].radius;
            vehicle->wheels[1].radius = vehicle->wheels[3].radius;
        }
    }
    if (!vehicle->wheels[3].radius) {
        if (!vehicle->wheels[0].radius) {
            vehicle->wheels[3].radius = vehicle->wheels[1].radius;
            vehicle->wheels[2].radius = vehicle->wheels[1].radius;
        } else {
            vehicle->wheels[3].radius = vehicle->wheels[0].radius;
            vehicle->wheels[2].radius = vehicle->wheels[0].radius;
        }
    }
    if (!vehicle->wheels[0].radius) {
        vehicle->wheels[0].radius = 22;
        vehicle->wheels[2].radius = 22;
        vehicle->wheels[1].radius = 22;
        vehicle->wheels[3].radius = 22;
    }
    for (k = 0; k < 4; k++) {
        vehicle->wheels[k].modelPart = findVehicleModelPart(&vehicle->model, CAR_DETAIL_HIGH, vehicleWheelModelParts[k]);
        if (!rebuild) {
            u8 tag = k + 5;
            vehicle->wheels[k].spriteCooldown = tag;
            vehicle->wheels[k].movingSpriteCooldown = tag;
            vehicle->wheels[k].fallingSpriteCooldown = tag;
        }
    }

    for (i = 0; i < VEHICLE_GEAR_COUNT; i++) {
        vehicle->gears[i].ratio = vehicle->driveSettings->gearRatios[i];
        vehicle->gears[i].wheelSpeedCoefficient = multiplyShiftRounded(
            vehicle->driveSettings->wheelScale,
            multiplyShiftRounded(vehicle->gears[i].ratio, vehicle->gears[i].ratio, 12), 12);
        for (j = 0; j < 4; j++) {
            vehicle->wheels[j].torqueStepScaleByGear[i] = 0x40000000 / (
                (s32)((u32)vehicle->wheels[j].contact->mass * vehicle->wheels[j].radius * vehicle->wheels[j].radius) / 2 +
                multiplyShiftRounded(vehicle->gears[i].ratio, vehicle->gears[i].ratio, 12));
            vehicle->wheels[j].torqueStepScaleByGear[i] = multiplyShiftRounded(vehicle->wheels[j].torqueStepScaleByGear[i], 0x2222, 18);
        }
    }

    computePartModelBounds(&vehicle->model, (ModelPoint *)&vehicle->bounds.minimum, (ModelPoint *)&vehicle->bounds.maximum);
    buildVehicleBoundsFaces(&vehicle->bounds);
    COPY_S16(&vehicle->scaledBounds.minimum.x, &vehicle->bounds.minimum.x);
    COPY_S16(&vehicle->scaledBounds.maximum.x, &vehicle->bounds.maximum.x);

    vehicle->scaledBounds.minimum.y =
        (vehicle->scaledBounds.minimum.y * vehicle->driveSettings->lowerBoundScale + 0x800) >> 12;
    vehicle->scaledBounds.minimum.x = adjustedBound(vehicle->scaledBounds.minimum.x, vehicle->driveSettings->widthAdjustment);
    vehicle->scaledBounds.maximum.x = adjustedBound(vehicle->scaledBounds.maximum.x, vehicle->driveSettings->widthAdjustment);
    vehicle->scaledBounds.minimum.z = adjustedBound(vehicle->scaledBounds.minimum.z, vehicle->driveSettings->lengthAdjustment);
    vehicle->scaledBounds.maximum.z = adjustedBound(vehicle->scaledBounds.maximum.z, vehicle->driveSettings->lengthAdjustment);
    buildVehicleBoundsFaces(&vehicle->scaledBounds);

    COPY_S16_TO_S32(boundsSize.component, &vehicle->bounds.size.x);
    Square0(&boundsSize, &boundsSize);
    {
        s32 sum = (u32)boundsSize.component[0] + boundsSize.component[1] + boundsSize.component[2];
        entityHeaderFromPayload(vehicle)->collisionRadius = SquareRoot0(sum / 4);
    }

    {
        s32 weight = 0;
        s32 n;
        SET_S32(weightedSum.component, 0, 0, 0);
        for (n = 0; n < 8; n++) {
            s32 cornerWeight = vehicle->contacts[n].mass;
            ADD_WEIGHTED_CORNER(&weightedSum, &vehicle->bounds.corners[n], cornerWeight);
            weight += (u32)cornerWeight;
        }
        STORE_WEIGHTED_CENTER(vehicle->contactCenter, weightedSum.component, weight);
    }

    for (i = 0; i < 6; i++) {
        s32 weight = 0;
        SET_S32(weightedSum.component, 0, 0, 0);
        for (m = 0; m < 4; m++) {
            s32 index = vehicleContactFaceCorners[i][m];
            s32 cornerWeight = vehicle->contacts[index].mass;
            ADD_WEIGHTED_CORNER(&weightedSum, &vehicle->bounds.corners[index], cornerWeight);
            weight += (u32)cornerWeight;
        }
        STORE_WEIGHTED_CENTER(vehicle->faceCenters[i], weightedSum.component, weight);
        switch (i) {
        case 0:
        case 3:
            vehicle->faceCenters[i].x = vehicle->bounds.corners[vehicleContactFaceCorners[i][0]].x;
            break;
        case 1:
        case 4:
            vehicle->faceCenters[i].y = vehicle->bounds.corners[vehicleContactFaceCorners[i][0]].y;
            break;
        case 2:
        case 5:
            vehicle->faceCenters[i].z = vehicle->bounds.corners[vehicleContactFaceCorners[i][0]].z;
            break;
        }
    }

    SET_S16(up, vehicle->transform.m[1], vehicle->transform.m[4], vehicle->transform.m[7]);
    gteAddScaledVec16To32Q12(vehicle->pivot, -vehicle->bounds.size.y / 2, up, vehicle->transform.t);

    if (!rebuild)
        transformContactPoints(vehicle);
    for (i = 0; i < 8; i++) {
        s32 scale;
        if (!rebuild) {
            ContactPoint *contact = &vehicle->contacts[i];
            COPY_S16(&contact->previousPosition.x, &contact->transformed.x);
        }
        vehicle->contacts[i].wheel = i < 4 ? &vehicle->wheels[i] : 0;
        scale = 0x40000000 / vehicle->contacts[i].mass;
        vehicle->contacts[i].accelerationScale = scale;
        vehicle->contacts[i].gravityForce = (u32)vehicle->contacts[i].mass * gravityAcceleration;
        vehicle->contacts[i].accelerationScale = multiplyShiftRounded(scale, 0x2222, 18);
        vehicle->contacts[i].inverseAccelerationScaleQ12 = 0x40000000 / vehicle->contacts[i].accelerationScale;
    }
    vehicle->contactsEnd = vehicle->contacts + 8;
    for (i = 0; i < 28; i++) {
        s32 r, l;
        vehicle->pairs[i].first = &vehicle->contacts[vehicleContactPairs[i][0]];
        vehicle->pairs[i].second = &vehicle->contacts[vehicleContactPairs[i][1]];
        r = vehicleContactPairs[i][1];
        l = vehicleContactPairs[i][0];
        SET_S32(delta,
            ((u32)vehicle->scaledBounds.corners[r].x - vehicle->scaledBounds.corners[l].x) << 12,
            ((u32)vehicle->scaledBounds.corners[r].y - vehicle->scaledBounds.corners[l].y) << 12,
            ((u32)vehicle->scaledBounds.corners[r].z - vehicle->scaledBounds.corners[l].z) << 12);
        vehicle->pairs[i].restLength = normalizeVec32To16(delta, &vehicle->pairs[i].direction.x);
        vehicle->pairs[i].useVehicleUp = (u32)i < 4;
    }
    vehicle->pairsEnd = vehicle->pairs + 28;
    for (i = 0; i < 4; i++) {
        s32 dot;
        vehicle->projectionLimits[i].left = &vehicle->pairs[projectionLimitPairs[i][0]].direction;
        vehicle->projectionLimits[i].right = &vehicle->pairs[projectionLimitPairs[i][1]].direction;
        dot = (u32)(vehicle->projectionLimits[i].left->x * vehicle->projectionLimits[i].right->x) +
              vehicle->projectionLimits[i].left->y * vehicle->projectionLimits[i].right->y +
              vehicle->projectionLimits[i].left->z * vehicle->projectionLimits[i].right->z + 0x800;
        dot >>= 12;
        vehicle->projectionLimits[i].minimum = (0u - roundedHalfRoot(0x1000 - dot)) << 12;
        vehicle->projectionLimits[i].maximum = roundedHalfRoot(dot + 0x1000);
        vehicle->projectionLimits[i].maximum = roundedHalfRoot(vehicle->projectionLimits[i].maximum + 0x1000);
        vehicle->projectionLimits[i].maximum = (u32)roundedHalfRoot(vehicle->projectionLimits[i].maximum + 0x1000) << 12;
    }
    vehicle->projectionLimitsEnd = vehicle->projectionLimits + 4;
    return vehicle->projectionLimitsEnd;
}
