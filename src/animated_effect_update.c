#include "gte_vector.h"
#include "game_random.h"
#include "entity_spawn.h"
#include "scaled_position.h"
#include "transform_basis.h"
#include "animated_effect.h"
#include "entity_storage.h"
#include "map_collision.h"

static inline s32 maximum(s32 a, s32 b) {
    s32 difference = a - b;
    return a - (difference & (difference >> 31));
}

void updateAnimatedEffect(struct Entity *entity) {
    AnimatedEffect *effect = (AnimatedEffect *)entity;
    MapCollisionHit hit;
    EffectPosition midpoint;
    TransformVector delta;
    EffectPosition spawn;
    EffectPosition *previous = &effect->previous;
    EffectPosition *current = &effect->current;
    s32 halfDistance, age;

    setEffectPosition(previous, current->x, current->y, current->z);
    gteAddScaledVec16To16Q12(&current->x, 0x88, &effect->offset.position.x, &current->x);
    midpoint.x = (effect->previous.x + effect->current.x) / 2;
    midpoint.y = (effect->previous.y + effect->current.y) / 2;
    midpoint.z = (effect->previous.z + effect->current.z) / 2;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(effect)->position,
                      midpoint.x, midpoint.y, midpoint.z);

    POSITION_DELTA(&delta, current, previous);
    halfDistance = gteVecLength(&delta.x) / 2;
    entityHeaderFromPayload(effect)->collisionRadius = maximum(effect->extent, halfDistance);

    if (traceMapSegment(previous, current, 0, &hit) == 1) {
        if (hit.entryIndex != -1) {
            applyMapEntryDamage(effect->contactDamage, hit.entryIndex, current);
        }
        requestEntityRemoval(effect);
        return;
    }

    if ((u32)effect->age > (effect->duration >> 1) && (nextGameRandom() & 63) == 1) {
        EffectPosition *point = &spawn;
        setEffectPosition(point, effect->current.x, effect->current.y - 80, effect->current.z);
        spawnBurstParticle(point, 2, 128, 0, 0, BURST_SILENT);
    }
    if (effect->frameTicks >= effect->ticksPerFrame) {
        if (effect->frame != 2) {
            effect->frame--;
        }
        effect->frameTicks = 0;
    }
    effect->frameTicks++;
    effect->width += 8;
    age = effect->age++;
    effect->height += 8;
    if ((u32)age > effect->duration) {
        requestEntityRemoval(effect);
    }
}
