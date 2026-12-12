#ifndef TM3_ACTOR_STEERING_H
#define TM3_ACTOR_STEERING_H

#include "actor_update.h"
#include "navigation_map.h"

StateAddress tryTimedRoamingPath(ActorUpdate *actor);
extern StateAddress steerActorAlongRoute(ActorUpdate *);
void refreshPursuitNodePath(ActorUpdate *actor);

/* Keep the linked helper names at their original addresses. */

void scaleThrottleToProbeHit(ActorUpdate *actor);
void startActorReverse(ActorUpdate *actor);
void resumeActorForwardGear(ActorUpdate *actor);

enum { FORWARD_PROBE, LEFT_PROBE, RIGHT_PROBE };

static inline s32 projectProbeComponent(s32 reach, s32 direction) {
    return (s32)((u32)reach * direction) / 4096;
}

static inline NavigationSlot *queryActorProbe(ActorUpdate *actor, s32 i, s16 *intersection) {
    return traceNavigationSegment(actor->region, actor->cell, actor->mapPosition.components,
                         actor->probeDelta[i], intersection);
}

/* A reverse probe uses half the projected distance in the opposite direction.
   Both Q12 products truncate towards zero. */
static inline s32 reverseProbeComponent(s16 reach, s16 heading) {
    s32 projected = projectProbeComponent(reach, heading);
    return -(projected * 2048) / 4096;
}

static inline NavigationSlot *queryReverseProbe(ActorUpdate *actor) {
    ++actor->reverseFrames;
    actor->probeDelta[FORWARD_PROBE][0] = reverseProbeComponent(actor->predictedTravel, actor->headingX);
    actor->probeDelta[FORWARD_PROBE][1] = reverseProbeComponent(actor->predictedTravel, actor->headingZ);
    actor->probeDelta[LEFT_PROBE][0] = 0;
    actor->probeDelta[LEFT_PROBE][1] = 0;
    actor->probeDelta[RIGHT_PROBE][0] = 0;
    actor->probeDelta[RIGHT_PROBE][1] = 0;
    return queryActorProbe(actor, FORWARD_PROBE, actor->probeIntersection);
}

static inline void setForwardProbes(ActorUpdate *actor) {
    actor->probeDelta[FORWARD_PROBE][0] = projectProbeComponent(actor->predictedTravel, actor->headingX);
    actor->probeDelta[FORWARD_PROBE][1] = projectProbeComponent(actor->predictedTravel, actor->headingZ);
    actor->probeDelta[LEFT_PROBE][0] = projectProbeComponent(actor->driveSettings->diagonalReach,
                                                  actor->headingX - actor->headingZ);
    actor->probeDelta[LEFT_PROBE][1] = projectProbeComponent(actor->driveSettings->diagonalReach,
                                                  actor->headingZ + actor->headingX);
    actor->probeDelta[RIGHT_PROBE][0] = projectProbeComponent(actor->driveSettings->diagonalReach,
                                                  actor->headingX + actor->headingZ);
    actor->probeDelta[RIGHT_PROBE][1] = projectProbeComponent(actor->driveSettings->diagonalReach,
                                                  actor->headingZ - actor->headingX);
}

#endif
