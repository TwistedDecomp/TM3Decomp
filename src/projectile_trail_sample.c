#include "psyq_matrix.h"
#include "vehicle_projectile.h"
#include "animated_effect.h"

#define SET_OFFSET(out, X, Y, Z) { \
    EffectPosition *dest = (out); \
    s32 x = (X), y = (Y), z = (Z); \
    dest->x = x; \
    dest->y = y; \
    dest->z = z; \
}

#define RECORD_POINT(track) { \
    ApplyMatrixSV(transform, (const TransformAxis *)&offset, (TransformAxis *)&effect->track[effect->trailIndex]); \
    effect->track[effect->trailIndex].x += (u16)effect->transform.t[0]; \
    effect->track[effect->trailIndex].y += (u16)effect->transform.t[1]; \
    effect->track[effect->trailIndex].z += (u16)effect->transform.t[2]; \
}

void sampleProjectileTrail(VehicleEffect *effect) {
    EffectOffset offset;
    s32 radius;
    Matrix *transform;

    if (effect->trailMode == 2) {
        EffectOffset velocity;
        velocity.position.x = effect->direction.x / 4;
        velocity.position.y = -256;
        velocity.position.z = effect->direction.z / 4;
        spawnBurstParticle(&effect->current, 2, effect->trailRadius, 0, &velocity, BURST_SILENT);
        return;
    }
    if (effect->trailMode == 3) {
        EffectOffset velocity;
        velocity.position.x = effect->direction.x / 4;
        velocity.position.y = -64;
        velocity.position.z = effect->direction.z / 4;
        spawnBurstParticle(&effect->current, 5, effect->trailRadius, 0, &velocity, BURST_SILENT);
        return;
    }
    if (effect->age % effect->trailInterval == 0) {
        if (++effect->trailIndex >= effect->trailCount)
            effect->trailIndex = 0;
    }
    transform = &effect->transform;
    radius = effect->trailRadius;
    SET_OFFSET(&offset.position, -radius, 0, -radius);
    RECORD_POINT(left);
    radius = effect->trailRadius;
    SET_OFFSET(&offset.position, radius, 0, -radius);
    RECORD_POINT(right);
    radius = effect->trailRadius;
    SET_OFFSET(&offset.position, 0, radius, -radius);
    RECORD_POINT(top);
}
