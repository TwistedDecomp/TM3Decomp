#include "entity_dispatch.h"

void dispatchEntityCollision(EntityHeader *first, EntityHeader *second) {
    s32 kind, index;
    CollisionCallback callback;

    if ((u32)first->kind > (u32)second->kind) {
        EntityHeader *temp = first;
        first = second;
        second = temp;
    }

    /* Each table row contains the pairs through its own entity kind. */
    kind = second->kind;
    index = ENTITY_PAIR_INDEX(first->kind, kind);
    callback = entityCollisionCallbacks[index];
    if (callback)
        callback(entityPayloadFromHeader(first), entityPayloadFromHeader(second));
}
