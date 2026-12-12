#include "entity_dispatch.h"

CollisionCallback lookupEntityCollisionHandler(s32 row, s32 column) {
    if ((u32)column < (u32)row) {
        s32 swap = row;
        row = column;
        column = swap;
    }
    return entityCollisionCallbacks[ENTITY_PAIR_INDEX(row, column)];
}
