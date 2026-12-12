#ifndef TM3_DEBRIS_MOTION_H
#define TM3_DEBRIS_MOTION_H

#include "gte_vector.h"
#include "game_random.h"
#include "gte_square.h"
#include "rounded_multiply.h"
#include "effect_position.h"
#include "physics_gravity.h"
#include "psyq_matrix.h"
#include "transform_basis.h"

/* Shared payload prefix of model and polygon debris. */
typedef struct {
    EffectPosition position;
    TransformVector fixed;
    s32 velocity[3], gravity;
    Matrix spin, transform;
    s32 collisionTicks;
} DebrisMotion;

static inline void randomDebrisAxis(TransformAxis *axis) {
    s32 x = nextGameRandom() % 128 - 64;
    s32 y = nextGameRandom() % 128 - 64;
    s32 z = nextGameRandom() % 128 - 64;

    axis->x = x;
    axis->y = y;
    axis->z = z;
    gteNormalizeVec16To16(&axis->x, &axis->x);
}

static inline void initializeDebrisMotion(DebrisMotion *motion,
                                          s32 x, s32 y, s32 z, const GteVector *velocity) {
    EffectPosition *origin = &motion->position;
    TransformVector *fixed = &motion->fixed;
    s32 *initialVelocity = motion->velocity, *gravity = &motion->gravity;
    s32 vx, vy, vz;
    s32 acceleration = (u32)gravityAcceleration << 12;

    setEffectPosition(origin, x, y, z);
    fixed->x = origin->x * 4096;
    fixed->y = origin->y * 4096;
    fixed->z = (s16)z * 4096;

    vx = velocity->component[0];
    vy = velocity->component[1];
    vz = velocity->component[2];
    initialVelocity[0] = vx;
    initialVelocity[1] = vy;
    initialVelocity[2] = vz;

    *gravity = acceleration;
    *gravity = multiplyShiftRounded(*gravity, 0x2222, 18);
    *gravity = multiplyShiftRounded(*gravity, 0x2222, 18);
    scaleVec32To32(initialVelocity, initialVelocity, 0x2222, 18);
}

static inline s32 roundDebrisCoordinate(s32 value) {
    return (s32)((u32)value + 0x800) >> 12;
}

static inline void advanceDebrisMotion(DebrisMotion *motion) {
    TransformVector *fixed = &motion->fixed;
    s32 *velocity = motion->velocity, *translation = motion->transform.t;
    u32 x, y, z, vx, vy, vz;

    motion->velocity[1] += (u32)motion->gravity;
    x = fixed->x;
    y = fixed->y;
    z = fixed->z;
    vx = velocity[0];
    vy = velocity[1];
    vz = velocity[2];
    x += vx;
    y += vy;
    z += vz;
    fixed->x = x;
    fixed->y = y;
    fixed->z = z;

    x = roundDebrisCoordinate(motion->fixed.x);
    y = roundDebrisCoordinate(motion->fixed.y);
    z = roundDebrisCoordinate(motion->fixed.z);
    translation[0] = x;
    translation[1] = y;
    translation[2] = z;
    MulMatrix(&motion->transform, &motion->spin);
    motion->collisionTicks = (u32)motion->collisionTicks - 1;
}

#endif
