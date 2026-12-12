#include "octagonal_distance.h"
#include "actor_update.h"
#include "gte_sqrt.h"
#include "navigation_map.h"


#define CHECK_NODE_REACHABILITY(actor, index, delta, selected)                                   \
    {                                                                                            \
        const NavigationNode *node = navigationNodeAt((s16)(index), &navigationMap);                \
        s32 distance;                                                                            \
        (delta)[0] = node->x - (actor)->mapPosition.point.x;                                     \
        (delta)[1] = node->z - (actor)->mapPosition.point.z;                                     \
        distance = SquareRoot0((u32)((delta)[0] * (delta)[0]) + (u32)((delta)[1] * (delta)[1])); \
        if (distance) {                                                                          \
            (actor)->nodeDirection[0] = (delta)[0] * 4096 / distance;                            \
            (actor)->nodeDirection[1] = (delta)[1] * 4096 / distance;                            \
        } else {                                                                                 \
            (actor)->nodeDirection[0] = 0;                                                       \
            (actor)->nodeDirection[1] = 0;                                                       \
        }                                                                                        \
        (actor)->nodeDistance = distance;                                                        \
        /* Retail tests the distance after narrowing it to a signed halfword. */                 \
        if ((actor)->nodeDistance > 8192)                                                        \
            (selected) = -1;                                                                     \
        else if (traceNavigationSegment((actor)->region, (actor)->cell, (actor)->mapPosition.components,  \
                               delta, 0))                                                        \
            (selected) = -1;                                                                     \
    }

s32 selectActorNavigationNode(ActorUpdate *actor, s32 previousNode) {
    s16 delta[2];
    NavigationCell *cell;
    s32 nearest;

    if (actor->cell->nodeCellIndex >= 0)
        cell = &actor->region->cells[actor->cell->nodeCellIndex];
    else
        cell = actor->cell;
    {
        s32 nearestDistance = 9999999;
        s32 i;
        nearest = -1;

        if (cell->nodeCount >= 2) {
            for (i = 0; i < cell->nodeCount; i++) {
                const NavigationNode *node = navigationNodeAt(cell->nodeIndices[i], &navigationMap);
                s32 distance = approximateDistance2D(node->x - actor->mapPosition.point.x,
                                             node->z - actor->mapPosition.point.z);
                if (distance < nearestDistance) {
                    nearestDistance = distance;
                    nearest = cell->nodeIndices[i];
                }
            }
        } else if (cell->nodeIndices) {
            nearest = cell->nodeIndices[0];
        }
    }
    if ((s16)nearest >= 0) {
        CHECK_NODE_REACHABILITY(actor, nearest, delta, nearest);
    }
    if ((s16)nearest < 0 && (s16)previousNode >= 0) {
        nearest = previousNode;
        CHECK_NODE_REACHABILITY(actor, previousNode, delta, nearest);
    }
    return (s16)nearest;
}
