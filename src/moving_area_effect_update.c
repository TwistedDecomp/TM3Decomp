#include "entity_spawn.h"
#include "ring_effect.h"
#include "effect_spawn_callbacks.h"

void updateMovingAreaEffect(MovingAreaEffect *effect) {
    s16 *position;
    s32 duration;
    s16 age;

    effect->color -= (u32)effect->colorStep;
    age = ++effect->age;
    duration = effect->duration;
    if (age >= duration / 4)
        effect->extent += effect->lateGrowth;
    else
        effect->extent += effect->earlyGrowth;
    {
        s32 x, y, z;
        entityHeaderFromPayload(effect)->collisionRadius = effect->extent;
        effect->matrix.transform.t[0] += (u32)effect->velocity.x;
        effect->matrix.transform.t[1] += (u32)effect->velocity.y;
        effect->matrix.transform.t[2] += (u32)effect->velocity.z;
        position = entityHeaderFromPayload(effect)->position;
        x = effect->matrix.transform.t[0];
        y = effect->matrix.transform.t[1];
        z = effect->matrix.transform.t[2];
        entityHeaderFromPayload(effect)->position[0] = x;
        position[1] = y;
        position[2] = z;
    }

    if (effect->duration < (s16)effect->age) {
        releaseCollisionCorners(&effect->corners);
        requestEntityRemoval(effect);
    } else if (effect->moving) {
        EffectPosition origin;
        EffectPosition *point = &origin;
        s32 x = position[0], y = position[1], z = position[2];
        setEffectPosition(point, x, y, z);
        releaseCollisionCorners(&effect->corners);
        if (!spawnCollisionCorners(&effect->corners, point, (struct Entity *)effect))
            requestEntityRemoval(effect);
    } else {
        clearAreaContactHistory(&effect->corners.contactHistory);
    }
}
