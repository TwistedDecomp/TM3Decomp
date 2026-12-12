#include "gte_vector.h"
#include "vehicle_pair_contact.h"
#include "physics_gravity.h"
#include "tracked_sound.h"
#include "psyq_matrix.h"
#include "game_random.h"
#include "vector_projection.h"
#include "rounded_multiply.h"
#include "heap_block.h"
#include "vehicle_collision_history.h"
#include "vehicle_lunge.h"
#include "vehicle_drill.h"
#include "vehicle_box_face.h"

extern u8 vehicleContactFaceCorners[6][4];
extern const char *vehicleRosterNames[];
extern const char ramKillFormat[];
/* The fourth halfword pads three-component short vectors. */

s16 relativeFrameTravel[4] = {0};
s16 ramDirection[4] = {0};
s32 collisionNormalDampingQ12 = 0;
s32 collisionTangentDampingQ12 = 0;
s32 gravityAcceleration = 0;
s32 collisionPenetrationScale = 0;
extern s16 contactNormalQ12[2][4];
extern s32 relativeContactVelocity[3];
extern s32 normalImpulse[3];
extern s32 localCornerFromFaceCenter[3];
extern s32 stagedCornerImpulse[2][8][3];
extern s16 frameTravel[2][4];

extern void triggerPlayerRumble(s32 viewport, s32 preset);

typedef struct {
    s16 m[3][3];
    s16 pad12;
    s32 t[3];
} Matrix2D;

typedef struct {
    struct VehicleWheel wheels[4];
    struct VehicleWheel *lastWheel;
    VehicleBounds scaledBounds, bounds;
    ModelVertex contactCenter;
    ModelVertex faceCenters[6];
    Matrix2D transform;
    s32 previousPosition[3];
    s32 pivot[3];
    ContactPoint contacts[8];
} VehiclePhysics;

#define VEC3_SUB_32(dest, right, left) { \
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

#define VEC3_SUB_32_TO_16(dest, right, left) { \
    const s32 *rhs = (right); \
    const s32 *lhs = (left); \
    s16 *out = (dest); \
    s32 x = (right)[0], y = rhs[1], z = rhs[2]; \
    s32 lx = (left)[0], ly = lhs[1], lz = lhs[2]; \
    x = (u32)x - lx; \
    y = (u32)y - ly; \
    z = (u32)z - lz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define VEC3_SUB_16(dest, right, left) { \
    const s16 *rhs = (right); \
    const s16 *lhs = (left); \
    s16 *out = (dest); \
    s32 x = (right)[0], y = rhs[1], z = rhs[2]; \
    s32 lx = (left)[0], ly = lhs[1], lz = lhs[2]; \
    x = (u32)x - lx; \
    y = (u32)y - ly; \
    z = (u32)z - lz; \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define VEC3_ZERO_FIXED_32(dest) { \
    s32 *out = (dest); \
    (dest)[0] = 0; \
    out[1] = 0; \
    out[2] = 0; \
}

#define VEC3_ZERO_PTR_32(dest) { \
    s32 *out = (dest); \
    out[0] = 0; \
    out[1] = 0; \
    out[2] = 0; \
}

#define ACCUMULATE_CONTACT_VELOCITY(point, op) { \
    ContactPoint *cp = (point); \
    s32 *out = relativeContactVelocity; \
    const s32 *v = cp->velocity; \
    s32 x = relativeContactVelocity[0], y = out[1], z = out[2]; \
    s32 vx = cp->velocity[0], vy = v[1], vz = v[2]; \
    x = (u32)x op vx; \
    y = (u32)y op vy; \
    z = (u32)z op vz; \
    relativeContactVelocity[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define ADD_CORNER_IMPULSE(dest, impulse) { \
    s32 *out = (dest); \
    const s32 *rhs = (impulse); \
    s32 x = out[0], y = out[1], z = out[2]; \
    s32 dx = (impulse)[0], dy = rhs[1], dz = rhs[2]; \
    x = (u32)x + dx; \
    y = (u32)y + dy; \
    z = (u32)z + dz; \
    out[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

s32 resolveVehicleCollision(VehicleVitals *first, VehicleVitals *second) {
    s16 cornerWeightQ12[4];
    u8 faceIndex[2];
    VehiclePhysics *bodies[2];
    Matrix inverse[2];
    s32 localFaceHit[2][3];
    s32 worldCenter[2][3];
    s32 centerDelta[3];
    s32 direction[3];
    VehicleVitals *vehicles[2];
    s32 writeCornerImpulses[2];
    s32 local[3];
    s16 displacement[4];
    s32 flags;
    s32 i, j, k, point;
    s32 separation;
    s32 newContactRecord;
    s32 normalForce;
    s32 scaled;
    const MapVertex *center;

    bodies[0] = (VehiclePhysics *)first->wheels;
    bodies[1] = (VehiclePhysics *)second->wheels;
    for (i = 0; i < 2; i++) {
        SetRotMatrix((Matrix *)&bodies[i]->transform);
        SetTransMatrix((Matrix *)&bodies[i]->transform);
        RotTrans(&bodies[i]->contactCenter, (GteVector *)worldCenter[i], &flags);
    }

    VEC3_SUB_32(centerDelta, worldCenter[1], worldCenter[0]);
    separation = gteVecLength(centerDelta);

    for (i = 0; i < 2; i++) {
        center = (const MapVertex *)&bodies[i]->contactCenter;
        TransposeMatrix((Matrix *)&bodies[i]->transform, &inverse[i]);
        {
            s16 *out = displacement;
            const s32 *rhs = worldCenter[1 - i];
            const s32 *lhs = bodies[i]->transform.t;
            s32 x = rhs[0], y = rhs[1], z = rhs[2];
            s32 lx = bodies[i]->transform.t[0], ly = lhs[1], lz = lhs[2];
            x = (u32)x - lx;
            y = (u32)y - ly;
            z = (u32)z - lz;
            displacement[0] = x;
            out[1] = y;
            out[2] = z;
        }
        ApplyMatrix(&inverse[i], (const TransformAxis *)displacement, (GteVector *)local);
        {
            const s32 *rhs = local;
            s32 *out = direction;
            s32 x = local[0], y = rhs[1], z = rhs[2];
            s32 lx = center->x, ly = center->y, lz = center->z;
            x = (u32)x - lx;
            y = (u32)y - ly;
            z = (u32)z - lz;
            direction[0] = x;
            out[1] = y;
            out[2] = z;
        }
        gteNormalizeVec32To32(direction, direction);
        faceIndex[i] = intersectVehicleBoxFace(center, direction,
                                     &bodies[i]->bounds.minimum, &bodies[i]->bounds.maximum,
                                     localFaceHit[i]);
        separation -= gteVecLength(localFaceHit[i]);
    }

    /* The center ray crosses both faces. Stage a response on each face. */
    if (separation < 0) {
        gteNormalizeVec32To16(centerDelta, contactNormalQ12[1]);
        {
            s16 *out = contactNormalQ12[0];
            s32 x = contactNormalQ12[1][0];
            s32 y = contactNormalQ12[1][1];
            s32 z = contactNormalQ12[1][2];
            contactNormalQ12[0][0] = -x;
            out[1] = -y;
            out[2] = -z;
        }
        for (i = 0; i < 2; i++) {
            u8 *corners;
            for (point = 0; point < 8; point++) {
                VEC3_ZERO_PTR_32(stagedCornerImpulse[i][point]);
            }
            corners = vehicleContactFaceCorners[faceIndex[i]];
            {
                const s16 *fc = &bodies[i]->faceCenters[faceIndex[i]].x;
                s32 x = localFaceHit[i][0], y = localFaceHit[i][1], z = localFaceHit[i][2];
                s32 cx = fc[0], cy = fc[1], cz = fc[2];
                x = (u32)x - cx;
                y = (u32)y - cy;
                z = (u32)z - cz;
                localFaceHit[i][0] = x;
                localFaceHit[i][1] = y;
                localFaceHit[i][2] = z;
            }
            /* Both offsets are now relative to this face's mass-weighted center. */
            for (j = 0; j < 4; j++) {
                cornerWeightQ12[j] = 4096;
                {
                    s32 *out = localCornerFromFaceCenter;
                    const s16 *cn = &bodies[i]->bounds.corners[corners[j]].x;
                    const s16 *fc = &bodies[i]->faceCenters[faceIndex[i]].x;
                    s32 x = cn[0], y = cn[1], z = cn[2];
                    s32 cx = fc[0], cy = fc[1], cz = fc[2];
                    x = (u32)x - cx;
                    y = (u32)y - cy;
                    z = (u32)z - cz;
                    localCornerFromFaceCenter[0] = x;
                    out[1] = y;
                    out[2] = z;
                }
                for (k = 0; k < 3; k++) {
                    s32 hit = *(localFaceHit[i] + k);
                    s32 corner = localCornerFromFaceCenter[k];
                    if ((hit ^ corner) < 0 && hit != 0 && corner != 0) {
                        s32 fraction = ((corner + hit) << 12) / corner;
                        if (fraction < 0)
                            fraction = 0;
                        cornerWeightQ12[j] = (cornerWeightQ12[j] * fraction + 0x800) >> 12;
                    }
                }
            }
            VEC3_ZERO_FIXED_32(relativeContactVelocity);
            for (j = 0; j < 4; j++) {
                ACCUMULATE_CONTACT_VELOCITY(&bodies[i]->contacts[corners[j]], +);
                ACCUMULATE_CONTACT_VELOCITY(&bodies[1 - i]->contacts[vehicleContactFaceCorners[faceIndex[1 - i]][j]], -);
            }
            relativeContactVelocity[0] /= 4;
            relativeContactVelocity[1] /= 4;
            relativeContactVelocity[2] /= 4;
            {
                s32 speed = dotVec32By16(relativeContactVelocity, contactNormalQ12[i]);
                scaled = multiplyShiftRounded(collisionNormalDampingQ12, speed, 12);
                normalForce = -(collisionPenetrationScale * separation + scaled);
                scaleVec16To32(normalImpulse, contactNormalQ12[i], normalForce, 12);
            }
            removeVectorProjection32(relativeContactVelocity, contactNormalQ12[i], relativeContactVelocity);
            scaleVec32To32(relativeContactVelocity, relativeContactVelocity, -collisionTangentDampingQ12, 12);
            for (j = 0; j < 4; j++) {
                addScaledVec32To32(stagedCornerImpulse[i][corners[j]], normalImpulse, cornerWeightQ12[j], 12);
                ADD_CORNER_IMPULSE(stagedCornerImpulse[i][corners[j]], relativeContactVelocity);
            }
        }
    } else {
        /* Test each world corner in the opposite box's local frame. */
        separation = 0;
        for (i = 0; i < 2; i++) {
            SetRotMatrix(&inverse[1 - i]);
            for (point = 0; point < 8; point++) {
                VEC3_ZERO_PTR_32(stagedCornerImpulse[i][point]);
                {
                    s16 *out = displacement;
                    ContactPoint *cp = &bodies[i]->contacts[point];
                    const s16 *rhs = &cp->transformed.x;
                    const s32 *lhs = bodies[1 - i]->transform.t;
                    s32 x = cp->transformed.x, y = rhs[1], z = rhs[2];
                    s32 lx = bodies[1 - i]->transform.t[0], ly = lhs[1], lz = lhs[2];
                    x = (u32)x - lx;
                    y = (u32)y - ly;
                    z = (u32)z - lz;
                    displacement[0] = x;
                    out[1] = y;
                    out[2] = z;
                }
                gteRotateVec16To32(displacement, local);
                if (local[0] > -bodies[1 - i]->bounds.size.x / 2 &&
                    local[0] < bodies[1 - i]->bounds.size.x / 2 &&
                    local[2] > -bodies[1 - i]->bounds.size.z / 2 &&
                    local[2] < bodies[1 - i]->bounds.size.z / 2 &&
                    local[1] > -bodies[1 - i]->bounds.size.y / 2 &&
                    local[1] < bodies[1 - i]->bounds.size.y / 2) {
                    s16 face;
                    separation = gteVecLength(local);
                    center = (const MapVertex *)&bodies[1 - i]->contactCenter;
                    {
                        const s32 *rhs = local;
                        s32 *out = direction;
                        s32 x = local[0], y = rhs[1], z = rhs[2];
                        s32 lx = center->x, ly = center->y, lz = center->z;
                        x = (u32)x - lx;
                        y = (u32)y - ly;
                        z = (u32)z - lz;
                        direction[0] = x;
                        out[1] = y;
                        out[2] = z;
                    }
                    gteNormalizeVec32To32(direction, direction);
                    face = intersectVehicleBoxFace(center, direction,
                                         &bodies[1 - i]->bounds.minimum, &bodies[1 - i]->bounds.maximum,
                                         localFaceHit[1 - i]);
                    separation -= gteVecLength(localFaceHit[1 - i]);
                    if (face >= 3) {
                        s16 *out = contactNormalQ12[1 - i];
                        s32 x = bodies[1 - i]->transform.m[0][face - 3];
                        s32 y = bodies[1 - i]->transform.m[1][face - 3];
                        s32 z = bodies[1 - i]->transform.m[2][face - 3];
                        out[0] = -x;
                        out[1] = -y;
                        out[2] = -z;
                    } else {
                        s16 *out = contactNormalQ12[1 - i];
                        s32 x = bodies[1 - i]->transform.m[0][face];
                        s32 y = bodies[1 - i]->transform.m[1][face];
                        s32 z = bodies[1 - i]->transform.m[2][face];
                        out[0] = x;
                        out[1] = y;
                        out[2] = z;
                    }
                    VEC3_ZERO_FIXED_32(relativeContactVelocity);
                    for (j = 0; j < 4; j++) {
                        s32 *out = relativeContactVelocity;
                        ContactPoint *cp = &bodies[1 - i]->contacts[vehicleContactFaceCorners[face][j]];
                        const s32 *v = cp->velocity;
                        s32 x = relativeContactVelocity[0], y = out[1], z = out[2];
                        s32 vx = cp->velocity[0], vy = v[1], vz = v[2];
                        x = (u32)x - vx;
                        y = (u32)y - vy;
                        z = (u32)z - vz;
                        relativeContactVelocity[0] = x;
                        out[1] = y;
                        out[2] = z;
                    }
                    relativeContactVelocity[0] /= 4;
                    relativeContactVelocity[1] /= 4;
                    relativeContactVelocity[2] /= 4;
                    ACCUMULATE_CONTACT_VELOCITY(&bodies[i]->contacts[point], +);
                    {
                        s32 speed = dotVec32By16(relativeContactVelocity, contactNormalQ12[1 - i]);
                        scaled = multiplyShiftRounded(collisionNormalDampingQ12, speed, 12);
                        normalForce = -(collisionPenetrationScale * separation + scaled);
                    }
                    removeVectorProjection32(relativeContactVelocity, contactNormalQ12[1 - i], relativeContactVelocity);
                    scaleVec16To32(normalImpulse, contactNormalQ12[1 - i], normalForce, 12);
                    scaleVec32To32(relativeContactVelocity, relativeContactVelocity, -collisionTangentDampingQ12, 12);
                    ADD_CORNER_IMPULSE(stagedCornerImpulse[i][point], normalImpulse);
                    ADD_CORNER_IMPULSE(stagedCornerImpulse[i][point], relativeContactVelocity);
                }
            }
        }
    }

    /* In the corner path the last interior corner supplies this separation. */
    if (separation < 0) {
        vehicles[0] = first;
        vehicles[1] = second;
        writeCornerImpulses[0] = 1;
        writeCornerImpulses[1] = 1;
        for (i = 0; i < 2; i++) {
            s32 result;
            switch (vehicles[i]->character) {
            case 0: /* Auger */
                result = tryAcquireDrillTarget(vehicles[1 - i], (DrillVehicle *)vehicles[i]);
                break;
            case 6: /* Hammerhead */
                result = applyLungeHit(vehicles[1 - i], (LungingVehicle *)vehicles[i]);
                break;
            default:
                result = 0;
                break;
            }
            if (result & PRESERVE_ATTACKER_IMPULSES)
                writeCornerImpulses[i] = 0;
            if (result & PRESERVE_TARGET_IMPULSES)
                writeCornerImpulses[1 - i] = 0;
        }
        newContactRecord = 0;
        for (i = 0; i < 2; i++) {
            VehicleCollisionRecord *record;
            for (record = ((VehicleCollisionHistory *)vehicles[i])->collisions; record != 0; record = record->next) {
                if (record->other == vehicles[1 - i])
                    break;
            }
            if (record != 0) {
                record->lastContactFrame = getBattleFrameNumber();
            } else {
                record = allocateHeapBlock(sizeof(*record));
                if (record != 0) {
                    record->other = vehicles[1 - i];
                    record->next = ((VehicleCollisionHistory *)vehicles[i])->collisions;
                    record->lastContactFrame = getBattleFrameNumber();
                    ((VehicleCollisionHistory *)vehicles[i])->collisions = record;
                    newContactRecord = 1;
                }
            }
            if (writeCornerImpulses[i]) {
                for (point = 0; point < 8; point++) {
                    ContactPoint *cp = &bodies[i]->contacts[point];
                    const s32 *in = stagedCornerImpulse[i][point];
                    s32 *out = cp->impulse;
                    s32 x = in[0], y = in[1], z = in[2];
                    cp->impulse[0] = x;
                    out[1] = y;
                    out[2] = z;
                }
            }
        }
        if (newContactRecord) {
            s32 speed;
            for (i = 0; i < 2; i++) {
                s16 *out = frameTravel[i];
                const s32 *rhs = vehicles[i]->transform.t;
                const s32 *lhs = vehicles[i]->previousPosition;
                s32 x = vehicles[i]->transform.t[0], y = rhs[1], z = rhs[2];
                s32 lx = vehicles[i]->previousPosition[0], ly = lhs[1], lz = lhs[2];
                x = (u32)x - lx;
                y = (u32)y - ly;
                z = (u32)z - lz;
                out[0] = x;
                out[1] = y;
                out[2] = z;
            }
            VEC3_SUB_16(relativeFrameTravel, frameTravel[0], frameTravel[1]);
            VEC3_SUB_32_TO_16(ramDirection, vehicles[0]->transform.t, vehicles[1]->transform.t);
            gteNormalizeVec16To16(ramDirection, ramDirection);
            speed = gteDotVec16Q12(relativeFrameTravel, ramDirection);
            {
                s32 sign = speed >> 31;
                speed = (speed ^ sign) - sign;
            }
            for (i = 0; i < 2; i++) {
                s32 coeff = (vehicles[i]->driveSettings->collisionDamageReceivedScale *
                             vehicles[1 - i]->driveSettings->collisionDamageDealtScale + 0x800) >> 12;
                scaled = (coeff * speed + 0x800) >> 12;
                applyVehicleDamage(vehicles[i], (u8 *)vehicles[1 - i], (scaled << 14) >> 12, 0,
                                   ramKillFormat, vehicleRosterNames[vehicles[1 - i]->character]);
                if (vehicles[i]->mode == 1) {
                    s32 preset;
                    if (speed < 43)
                        preset = 7;
                    else if (speed < 85)
                        preset = 8;
                    else if (speed < 128)
                        preset = 9;
                    else
                        preset = 10;
                    triggerPlayerRumble(vehicles[i]->viewport, preset);
                }
            }
            nextGameRandom();
            spawnEntity(ENTITY_TRACKED_SOUND, 29,
                        SOUND_WITH_POSITION | SOUND_WITH_VOLUME | SOUND_VARY_PITCH,
                          (vehicles[0]->transform.t[0] + vehicles[1]->transform.t[0]) / 2,
                          (vehicles[0]->transform.t[1] + vehicles[1]->transform.t[1]) / 2,
                          (vehicles[0]->transform.t[2] + vehicles[1]->transform.t[2]) / 2,
                          speed << 3);
        }
        return separation;
    }
    return 0;
}
