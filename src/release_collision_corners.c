#include "entity_spawn.h"
#include "entity_list.h"

void releaseCollisionCorners(CollisionCornerGroup *group) {
    s32 i;
    clearAreaContactHistory(&group->contactHistory);
    for (i = 0; i < COLLISION_CORNER_COUNT; i++) {
        requestEntityRemoval(group->corners[i]);
    }
}
