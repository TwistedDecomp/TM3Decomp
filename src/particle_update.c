#include "entity_spawn.h"
#include "physics_gravity.h"
#include "gte_rotation.h"
#include "particle_effect.h"

static inline s32 advanceCoordinate(s32 position, s32 velocity) {
    s32 displacement = (s32)((u32)velocity + 512) >> 10;
    return (u32)position + displacement;
}

void updateParticleTriangles(ParticleEffect *effect) {
    s32 active = 12;
    s32 i;

    for (i = 0; i < 12; i++) {
        if (effect->groundY < effect->particles[i].matrix.transform.t[1]) {
            active--;
        } else {
            Matrix *matrix = &effect->particles[i].matrix.transform;
            s32 sum = (u16)effect->particles[i].angle + (u16)effect->particles[i].angularVelocity;

            effect->particles[i].velocity[1] = (u32)effect->particles[i].velocity[1] + gravityAcceleration;
            effect->particles[i].angle = sum;
            effect->particles[i].matrix.transform.t[0] =
                advanceCoordinate(effect->particles[i].matrix.transform.t[0], effect->particles[i].velocity[0]);
            effect->particles[i].matrix.transform.t[2] =
                advanceCoordinate(effect->particles[i].matrix.transform.t[2], effect->particles[i].velocity[2]);
            effect->particles[i].matrix.transform.t[1] =
                advanceCoordinate(effect->particles[i].matrix.transform.t[1], effect->particles[i].velocity[1]);
            RotMatrixY((s16)sum, matrix);
            RotMatrixX(effect->particles[i].angle, matrix);
        }
    }
    if (active == 0) {
        requestEntityRemoval(effect);
    }
}
