#include "gte_vector.h"
#include "psyq_matrix.h"
#include "scaled_position.h"
#include "battle_state.h"
#include "player_view.h"
#include "gte_long_vector.h"
#include "gte_sqrt.h"
#include "map_collision.h"
#include "effect_matrix.h"

#include "battle_vehicle.h"

extern void findNearestType1Spawn(TransformVector *, const TransformVector *);

#define SET_VEC(dst, vx, vy, vz) { \
    __typeof__(dst) _d = (dst); \
    s32 _x = (vx); \
    s32 _y = (vy); \
    s32 _z = (vz); \
    _d->x = _x; \
    _d->y = _y; \
    _d->z = _z; \
}

#define VEC_COPY(dst, src) { \
    __typeof__(dst) _d = (dst); \
    __typeof__(src) _s = (src); \
    s32 _x = _s->x; \
    s32 _y = _s->y; \
    s32 _z = _s->z; \
    _d->x = _x; \
    _d->y = _y; \
    _d->z = _z; \
}

#define VEC_ADD(dst, a, b) { \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    __typeof__(dst) _d = (dst); \
    s32 _x = _a->x; \
    s32 _y = _a->y; \
    s32 _z = _a->z; \
    s32 _bx = _b->x; \
    s32 _by = _b->y; \
    s32 _bz = _b->z; \
    _x = (u32)_x + _bx; \
    _y = (u32)_y + _by; \
    _z = (u32)_z + _bz; \
    _d->x = _x; \
    _d->y = _y; \
    _d->z = _z; \
}

#define VEC_ROUND_Q12(dst, src) { \
    __typeof__(dst) _d = (dst); \
    s32 _x = (src)[0]; \
    s32 _y = (src)[1]; \
    s32 _z = (src)[2]; \
    _d->x = (s32)((u32)_x + 0x800) >> 12; \
    _d->y = (s32)((u32)_y + 0x800) >> 12; \
    _d->z = (s32)((u32)_z + 0x800) >> 12; \
}

static inline MapCollisionVector *faceEdge(MapCollisionFace *face, s32 index) {
    return &face->edges[index];
}

static inline s32 fastAbs(s32 x) {
    s32 m = x >> 31;
    return (x ^ m) - m;
}

static inline void setViewAxes(PlayerView *camera, const BattleVehicle *vehicle, s32 allowVertical) {
    if (allowVertical && !camera->forward.x && !camera->forward.z) {
        SET_VEC(&camera->up, -vehicle->matrix.m[2], 0, -vehicle->matrix.m[8]);
        gteNormalizeVec16To16(&camera->up.x, &camera->up.x);
        gteCrossVec16Q12(&camera->up.x, &camera->forward.x, &camera->right.x);
    } else {
        SET_VEC(&camera->right, camera->forward.z, 0, -camera->forward.x);
        gteNormalizeVec16To16(&camera->right.x, &camera->right.x);
        gteCrossVec16Q12(&camera->forward.x, &camera->right.x, &camera->up.x);
        gteNormalizeVec16To16(&camera->up.x, &camera->up.x);
    }
}

void updatePlayerCamera(PlayerView *camera, InputSlot *input) {
    BattleVehicle *vehicle = camera->selectedEntity;

    if (!vehicle) {
        buildPlayerViewMatrix(camera);
        return;
    }
    {
        TransformVector delta;
        u16 button;

        VEC_COPY(&camera->previous, &camera->position);
        button = gBattleState.participants[input - controllerInputSlots].settings.bindings[input->bindingProfile].buttons[BIND_CHANGE_VIEW];
        if ((input->inputFlags & button) && !gBattleState.battleMode && camera->viewMode != CAMERA_MAP_MARKER) {
            switch (camera->viewMode) {
            case CAMERA_IN_CAR:
                updateVehicleCameraBasis(camera, vehicle, 1);
                break;
            case CAMERA_CLOSE:
            case CAMERA_MEDIUM:
            case CAMERA_FAR:
                {
                    TransformAxis direction;
                    SET_VEC(&direction, vehicle->matrix.m[2], 0, vehicle->matrix.m[8]);
                    gteNormalizeVec16To16(&direction.x, &direction.x);
                    gteAddScaledVec16To32Q12(&camera->position.x, cameraFollowDistances[camera->viewMode], &direction.x, &vehicle->position.x);
                    camera->position.y -= 192u;
                    POSITION_DELTA(&delta, &vehicle->position, &camera->position);
                    gteNormalizeVec32To16(&delta.x, &camera->forward.x);
                    setViewAxes(camera, vehicle, 0);
                }
                break;
            }
            camera->viewOffset = 0;
        } else {
            switch (camera->viewMode) {
            case CAMERA_IN_CAR:
                updateVehicleCameraBasis(camera, vehicle, 0);
                break;
            case CAMERA_CLOSE:
            case CAMERA_MEDIUM:
            case CAMERA_FAR:
            case CAMERA_HIGH_CHASE:
                {
                    TransformAxis heading;
                    Matrix rotation;
                    TransformAxis horizontal, cross;
                    MapCollisionHit hit;
                    TransformAxis start, end;
                    s32 hits;

                    camera->position.y += 4u;
                    if (fastAbs(vehicle->matrix.m[5]) < 0xDDB)
                        SET_VEC(&heading, -vehicle->matrix.m[2], 0, -vehicle->matrix.m[8])
                    else
                        SET_VEC(&heading, -vehicle->matrix.m[1], 0, -vehicle->matrix.m[7]);
                    gteNormalizeVec16To16(&heading.x, &heading.x);
                    if (camera->viewOffset) {
                        camera->viewOffset &= 0xFFF;
                        setRotationMatrixY(camera->viewOffset, &rotation);
                        ApplyMatrixSV(&rotation, &heading, &heading);
                    }
                    if (((input->previousButtons & button) && !gBattleState.battleMode) ||
                        camera->viewChanged || camera->viewOffset) {
                        gteAddScaledVec16To32Q12(&camera->position.x, cameraFollowDistances[camera->viewMode], &heading.x, &vehicle->position.x);
                    } else {
                        s32 distance, turn;
                        POSITION_DELTA(&delta, &vehicle->position, &camera->position);
                        delta.y -= (u32)cameraHeightOffsets[camera->viewMode];
                        distance = SquareRoot0(gteNormalizeVec32To16(&delta.x, &horizontal.x));
                        gteAddScaledVec16To32Q12(&camera->position.x, (u32)distance - cameraFollowDistances[camera->viewMode], &horizontal.x, &camera->position.x);
                        SET_VEC(&delta, (u32)camera->position.x - vehicle->position.x, 0, (u32)camera->position.z - vehicle->position.z);
                        gteNormalizeVec32To16(&delta.x, &horizontal.x);
                        gteCrossVec16Q12(&horizontal.x, &heading.x, &cross.x);
                        turn = cross.y;
                        if (gteDotVec16(&horizontal.x, &heading.x) < 0) {
                            if (turn >= 0)
                                turn = 0x2000 - turn;
                            else
                                turn = turn - 0x2000;
                            turn = (turn + 16) >> 5;
                        } else {
                            turn = (turn + 16) >> 5;
                        }
                        setRotationMatrixY(turn, &rotation);
                        POSITION_DELTA(&delta, &camera->position, &vehicle->position);
                        ApplyMatrixLV(&rotation, &delta, &delta);
                        VEC_ADD(&camera->position, &delta, &vehicle->position);
                    }

                    {
                        s32 height = (u32)vehicle->position.y - 68;
                        if (camera->position.y > height)
                            camera->position.y = height;
                    }
                    {
                        s32 height = (u32)traceMapGroundHeight(camera->position.x, camera->position.y, camera->position.z) - cameraHeightOffsets[camera->viewMode];
                        if (camera->position.y > height)
                            camera->position.y = height;
                    }
                    POSITION_DELTA(&delta, &camera->position, &camera->previous);
                    if (gteVecLengthSq(&delta.x) < 64)
                        VEC_COPY(&camera->position, &camera->previous);

                    hits = 0;
                    VEC_COPY(&start, &vehicle->position);
                    VEC_COPY(&end, &camera->position);
                    do {
                        if (traceMapSegment(&start, &end, 1, &hit) != 1)
                            goto done_trace;
                        hits++;
                        if (hits < 4) {
                            VEC_ROUND_Q12(&end, hit.position);
                        }
                    } while (hits < 4);
                    VEC_COPY(&start, &vehicle->position);
                    VEC_COPY(&end, &camera->position);
                    traceMapSegment(&start, &end, 0, &hit);
                    hits = 0;
                    VEC_ROUND_Q12(&camera->position, hit.position);
                done_trace:
                    if (hits > 0) {
                        if (hits == 1) {
                            MapCollisionFace triangle;
                            TransformVector a, b, n, crossing;
                            MapSegment edge;
                            s32 i;

                            triangle.vertices[0].attribute.vertexCount = 3;
                            triangle.vertices[1].attribute.materialIndex = 0;
                            triangle.vertices[2].attribute.mapEntryIndex = -1;
                            triangle.vertices[3].attribute.raw = -1;
                            triangle.edges[0].attribute.collisionEnabled = 1;
                            VEC_COPY(&triangle.vertices[0], &vehicle->position);
                            VEC_COPY(&triangle.vertices[1], &camera->position);
                            VEC_COPY(&triangle.vertices[2], &end);
                            for (i = 0; i < triangle.vertices[0].attribute.vertexCount; i++) {
                                POSITION_DELTA(&triangle.edges[i], &triangle.vertices[(i + 1) % triangle.vertices[0].attribute.vertexCount], &triangle.vertices[i]);
                            }
                            VEC_COPY(&a, faceEdge(&triangle, 0));
                            VEC_COPY(&b, faceEdge(&triangle, 1));
                            OuterProduct0((const GteVector *)&a, (const GteVector *)&b, (GteVector *)&n);
                            VEC_COPY((TransformVector *)triangle.normal, &n);
                            for (i = 0; i < hit.face->vertices[0].attribute.vertexCount; i++) {
                                VEC_COPY((TransformVector *)edge.start, &hit.face->vertices[i]);
                                POSITION_DELTA((TransformVector *)edge.delta, &hit.face->vertices[(i + 1) % hit.face->vertices[0].attribute.vertexCount], (TransformVector *)edge.start);
                                if (projectSegmentOntoFace(&triangle, &edge, 0, (s32 *)&crossing) >= 0) {
                                    VEC_ROUND_Q12(&end, (s32 *)&crossing);
                                    POSITION_DELTA(&end, &end, &vehicle->position);
                                    gteNormalizeVec16To16(&end.x, &end.x);
                                    gteScaleVec16To16Q12(&end.x, cameraFollowDistances[camera->viewMode], &end.x);
                                    VEC_ADD(&end, &end, &vehicle->position);
                                    break;
                                }
                            }
                        }
                        VEC_COPY(&camera->position, &end);
                    }

                    POSITION_DELTA(&delta, &vehicle->position, &camera->position);
                    gteNormalizeVec32To32(&delta.x, &delta.x);
                    POSITION_DELTA(&delta, &delta, &camera->forward);
                    if (gteVecLengthSq(&delta.x) >= 256)
                        VEC_ADD(&camera->forward, &camera->forward, &delta);
                    setViewAxes(camera, vehicle, 1);
                }
                break;
            case CAMERA_MAP_MARKER:
                {
                    s32 height;
                    findNearestType1Spawn(&camera->position, &vehicle->position);
                    height = (u32)traceMapGroundHeight(camera->position.x, camera->position.y, camera->position.z) - 68;
                    if (camera->position.y > height)
                        camera->position.y = height;
                    POSITION_DELTA(&delta, &vehicle->position, &camera->position);
                    gteNormalizeVec32To16(&delta.x, &camera->forward.x);
                    setViewAxes(camera, vehicle, 1);
                }
                break;
            }
        }
        camera->viewChanged = 0;
    }
    buildPlayerViewMatrix(camera);
}
