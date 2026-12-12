#include "impact_positions.h"
#include "gte_square.h"

#include "entity_list.h"

extern void dispatchEntityCollision(EntityHeader *first, EntityHeader *second);

static inline void subtractGtePositions(GteVector *out, const EffectPosition *first,
                                        const EffectPosition *second) {
    s32 x = first->x, y = first->y, z = first->z;
    s32 otherX = second->x, otherY = second->y, otherZ = second->z;

    x -= otherX;
    y -= otherY;
    z -= otherZ;
    out->component[0] = x;
    out->component[1] = y;
    out->component[2] = z;
}

s32 checkEntityPairCollision(struct Entity *first, CollisionCorner *corner) {
    EffectPosition firstPosition, secondPosition;
    GteVector delta, squared;
    EffectPosition *from = &firstPosition, *to = &secondPosition;
    GteVector *out;
    u32 radius = (u32)entityHeaderFromPayload(first)->collisionRadius +
                 entityHeaderFromPayload(corner->owner)->collisionRadius;
    s32 radiusSquared = (s32)(radius * radius);
    s32 distanceSquared;

    copyPosition(from, first);
    copyPosition(to, corner->owner);
    out = &delta;
    subtractGtePositions(out, from, to);
    Square0(out, &squared);
    distanceSquared = (s32)((u32)squared.component[0] + squared.component[1] + squared.component[2]);
    if (distanceSquared < radiusSquared) {
        dispatchEntityCollision(entityHeaderFromPayload(first), entityHeaderFromPayload(corner->owner));
    }
    return 1;
}
