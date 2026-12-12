#ifndef TM3_ACTOR_PATH_H
#define TM3_ACTOR_PATH_H

#include "actor_update.h"
#include "gte_sqrt.h"
#include "navigation_map.h"

void calculateActorPathSpeed(ActorUpdate *actor);

enum ActorRouteStep { START_ACTOR_ROUTE, FOLLOW_ACTOR_ROUTE };

/* Both traces use a signed halfword displacement and a Q12 direction.
 * Above 8192 units of SDK distance, trace twice the Q12 direction. */
#define TRACE_ROUTE_DELTA(actor, node, delta, direction, distance, hit) { \
    (delta)[0] = (node)->x - (actor)->mapPosition.point.x; \
    (delta)[1] = (node)->z - (actor)->mapPosition.point.z; \
    { \
        s32 length = SquareRoot0((u32)((delta)[0] * (delta)[0]) + (u32)((delta)[1] * (delta)[1])); \
        if (length) { \
            (direction).x = (delta)[0] * 4096 / length; \
            (direction).z = (delta)[1] * 4096 / length; \
        } else { \
            (direction).x = 0; \
            (direction).z = 0; \
        } \
        (distance) = length; \
    } \
    if ((distance) > 8192) { \
        (delta)[0] = (direction).x * 2; \
        (delta)[1] = (direction).z * 2; \
        (distance) = 8192; \
    } \
    (hit) = traceNavigationSegment((actor)->region, (actor)->cell, \
                                   (actor)->mapPosition.components, (delta), 0); \
}

/* Starting a route probes its second node with a temporary delta. Following
 * a route updates the actor's target delta and probes its current next node. */
#define TRACE_ACTOR_ROUTE(actor, step, direction, distance, hit) { \
    if ((step) == FOLLOW_ACTOR_ROUTE) { \
        TRACE_ROUTE_DELTA(actor, navigationNodeAt((actor)->nextNode, &navigationMap), \
                          (actor)->targetDelta, direction, distance, hit); \
    } else { \
        NavigationNode *nodes = navigationMap.nodes; \
        s16 localDelta[2]; \
        TRACE_ROUTE_DELTA(actor, &nodes[(u16)(actor)->path[1]], localDelta, direction, distance, hit); \
    } \
}

static inline void beginActorPath(ActorUpdate *actor, u32 count) {
    if (count >= 2) {
        NavigationPoint direction;
        s32 distance;
        NavigationSlot *hit;
        TRACE_ACTOR_ROUTE(actor, START_ACTOR_ROUTE, direction, distance, hit);
        if (hit) {
            actor->pathIndex = 0;
        } else {
            actor->pathIndex = 1;
        }
    } else {
        actor->pathIndex = 0;
    }

    actor->nextNode = actor->path[actor->pathIndex];
    calculateActorPathSpeed(actor);
}

#endif
