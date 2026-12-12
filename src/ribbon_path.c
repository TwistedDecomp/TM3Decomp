#include "gte_vector.h"
#include "psyq_matrix.h"
#include "game_random.h"
#include "battle_vehicle.h"
#include "entity_storage.h"
#include "transform_basis.h"
#include "rotating_quad.h"

extern s32 rcos(s32 angle);
extern s32 rsin(s32 angle);

#define READ_ENTITY_POSITION(out, entity) { \
    const s16 *p = ((EntityHeader *)(entity))[-1].position; \
    setEffectPosition(out, p[0], p[1], p[2]); \
}

#define POSITION_SUM(dest, base, delta) { \
    const EffectPosition *first = (base); \
    const EffectPosition *second = (delta); \
    EffectPosition *out = (dest); \
    s32 x = first->x; \
    s32 y = first->y; \
    s32 z = first->z; \
    s32 dx = second->x; \
    s32 dy = second->y; \
    s32 dz = second->z; \
    x = (u32)x + dx; \
    y = (u32)y + dy; \
    z = (u32)z + dz; \
    out->x = x; \
    out->y = y; \
    out->z = z; \
}

#define MAXIMUM(A, B) ({ \
    s32 left = (A), right = (B); \
    s32 difference = (u32)left - right; \
    (u32)left - (difference & (difference >> 31)); \
})

s32 updateRibbonPath(RibbonEffect *effect) {
    EffectPosition position;
    TransformVector direction;
    EffectPosition offset, rotated;
    struct Entity *owner = effect->owner;
    struct Entity *target;
    s32 length, stepRange, minStep, distance = 0;

    READ_ENTITY_POSITION(&position, owner);
    setEffectPosition(&effect->start, position.x, position.y, position.z);
    target = effect->target;
    if (target && isBattleVehicleRegistered(target)) {
        const s16 *targetPosition = entityHeaderFromPayload(target)->position;
        s32 targetX = targetPosition[0], targetY = targetPosition[1], targetZ = targetPosition[2];

        setEffectPosition(&position, targetX, targetY, targetZ);
        setEffectPosition(&effect->end, targetX, targetY, targetZ);
    } else {
        offset.x = (rcos(effect->age << 7) * 1024 + 2048) >> 12;
        offset.y = 64;
        offset.z = (rsin(effect->age << 7) * 1024 + 2048) >> 12;
        ApplyMatrixSV(&((RotatingQuad *)owner)->matrix.transform, (const TransformAxis *)&offset, (TransformAxis *)&rotated);
        POSITION_SUM(&offset, &position, &rotated);
        setEffectPosition(&effect->end, offset.x, offset.y, offset.z);
    }

    effect->pointCount = 0;
    effect->transform.t[0] = effect->start.x;
    effect->transform.t[1] = effect->start.y;
    effect->transform.t[2] = effect->start.z;
    POSITION_DELTA(&direction, &effect->end, &effect->start);
    length = gteVecLength(&direction.x);
    stepRange = MAXIMUM(40, length / 2);
    minStep = MAXIMUM(40, length / 16);
    effect->points[effect->pointCount].x = 0;
    effect->points[effect->pointCount].y = 0;
    effect->points[effect->pointCount].z = 0;
    ++effect->pointCount;
    while (effect->pointCount < 15 && distance < length) {
        distance += MAXIMUM(minStep, nextGameRandom() % stepRange);
        if (distance >= length) {
            distance = length;
            effect->points[effect->pointCount].x = 0;
            effect->points[effect->pointCount].z = 0;
        } else {
            effect->points[effect->pointCount].x = nextGameRandom() % (stepRange / 8);
            effect->points[effect->pointCount].z = nextGameRandom() % (stepRange / 8);
        }
        effect->points[effect->pointCount].y = distance;
        ++effect->pointCount;
    }

    gteNormalizeVec32To32(&direction.x, &direction.x);
    effect->transform.m[1] = direction.x;
    effect->transform.m[4] = direction.y;
    effect->transform.m[7] = direction.z;
    effect->transform.m[0] = direction.z;
    effect->transform.m[3] = 0;
    effect->transform.m[6] = -direction.x;
    orthonormalizeRotationColumns(&effect->transform, 1, 0);
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(effect)->position,
              effect->end.x, effect->end.y, effect->end.z);
    return ++effect->age;
}
