#include "actor_update.h"
#include "navigation_angle.h"
#include "navigation_map.h"
#include "gte_sqrt.h"

static inline s32 navigationArcCosine(s32 cosine, const s16 *angles) {
    cosine = clampNavigationCosine(cosine);
    return cosine < 0 ? 2048 + angles[-cosine] : 2048 - angles[cosine];
}

void handleActorNavigationTrigger(ActorUpdate *actor) {
    const NavigationNode *entry, *neighbor;
    s16 direction[2], heading[2];
    s32 i, length, cosine, angle;

    if (actor->node != actor->previousNode) {
        actor->jumpNodeHandled = 0;
        actor->turboNodeHandled = 0;
    }
    if (actor->node < 0)
        return;

    entry = navigationNodeAt(actor->node, &navigationMap);
    if (entry->kind == NAV_NODE_TURBO && !actor->turboNodeHandled) {
        if (actor->nodeDistance > entry->arrivalDistance)
            return;
        for (i = entry->edgeCount - 1; i >= 0; i--) {
            const NavigationMap *map = &navigationMap;
            const s16 *angles = navigationAsinAngles;
            u16 neighborIndex = (u16)map->nodes[actor->node].edges[i].neighbor;

            neighbor = navigationNodeAt(neighborIndex, map);
            if (neighbor->kind != NAV_NODE_TURBO_DIRECTION)
                continue;

            direction[0] = neighbor->x - map->nodes[actor->node].x;
            direction[1] = neighbor->z - map->nodes[actor->node].z;
            length = SquareRoot0((u32)(direction[0] * direction[0]) +
                                 (u32)(direction[1] * direction[1]));
            if (length) {
                direction[0] = direction[0] * 4096 / length;
                direction[1] = direction[1] * 4096 / length;
            } else {
                direction[0] = 0;
                direction[1] = 0;
            }
            heading[0] = actor->headingX;
            heading[1] = actor->headingZ;
            cosine = (s32)((u32)(heading[0] * direction[0]) +
                           (u32)(heading[1] * direction[1])) / 4096;
            angle = navigationArcCosine(cosine, angles);
            /* The direction must be within about 30 degrees of the heading. */
            if (angle < 684) {
                actor->turboFrames = 30;
                actor->turboNodeHandled = 1;
            }
            return;
        }
    } else {
        entry = navigationNodeAt(actor->node, &navigationMap);
        if (entry->kind != NAV_NODE_JUMP || actor->jumpNodeHandled ||
            actor->nodeDistance > entry->arrivalDistance)
            return;
        actor->controls.specialAction = ACTION_JUMP;
        actor->jumpNodeHandled = 1;
    }
}
