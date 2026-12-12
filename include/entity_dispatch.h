#ifndef TM3_ENTITY_DISPATCH_H
#define TM3_ENTITY_DISPATCH_H

#include "entity_storage.h"

/* Both consumers order the kinds before indexing. */
#define ENTITY_PAIR_INDEX(lower, higher) ((higher) * ((higher) + 1) / 2 + (lower))
#define ENTITY_PAIR_COUNT (ENTITY_KIND_COUNT * (ENTITY_KIND_COUNT + 1) / 2)

typedef s32 (*CollisionCallback)(struct Entity *first, struct Entity *second);
extern EntityType entityTypes[ENTITY_KIND_COUNT];
extern CollisionCallback entityCollisionCallbacks[ENTITY_PAIR_COUNT];

CollisionCallback lookupEntityCollisionHandler(s32 firstKind, s32 secondKind);
void dispatchEntityCollision(EntityHeader *first, EntityHeader *second);

#endif
