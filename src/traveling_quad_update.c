#include "gte_vector.h"
#include "entity_spawn.h"
#include "scaled_position.h"
#include "traveling_quad.h"
#include "impact_positions.h"
#include "map_collision.h"

void updateTravelingQuad(TravelingQuad *quad) {
    TransformVector *vector;
    MapCollisionHit hit;
    EffectPosition midpoint;
    TransformVector delta;
    EffectPosition *current = &quad->position, *previous = &quad->previous;
    s32 halfLength, difference;

    setEffectPosition(previous, current->x, current->y, current->z);
    gteAddScaledVec16To16Q12(&current->x, 0x88, &quad->direction.x, &current->x);
    midpoint.x = (quad->previous.x + quad->position.x) / 2;
    midpoint.y = (quad->previous.y + quad->position.y) / 2;
    midpoint.z = (quad->previous.z + quad->position.z) / 2;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(quad)->position,
                      midpoint.x, midpoint.y, midpoint.z);
    quad->matrix.t[0] = midpoint.x;
    quad->matrix.t[1] = midpoint.y;
    quad->matrix.t[2] = midpoint.z;

    vector = &delta;
    subtractPositions(vector, current, previous);
    halfLength = gteVecLength(&vector->x) / 2;
    /* The collision radius covers at least half the step between samples. */
    difference = quad->initialExtent - halfLength;
    entityHeaderFromPayload(quad)->collisionRadius = quad->initialExtent - (difference & (difference >> 31));

    if (traceMapSegment(previous, current, 0, &hit) == 1) {
        if (hit.entryIndex != -1)
            applyMapEntryDamage((s32)((u32)quad->impactStrength + 0x800) >> 12, hit.entryIndex, current);
    } else {
        u32 age;
        quad->width += 32;
        quad->color -= quad->fadeStep;
        age = quad->age++;
        if (age <= quad->lifetime)
            return;
    }
    requestEntityRemoval(quad);
}
