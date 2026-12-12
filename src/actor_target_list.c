#include "octagonal_distance.h"
#include "actor_update.h"
#include "navigation_angle.h"
#include "battle_state.h"
#include "gte_sqrt.h"
#include "navigation_map.h"


static inline s32 directionDotQ12(const s16 *a, const s16 *b) {
    return (s32)((u32)(a[0] * b[0]) + a[1] * b[1]) / 4096;
}
static inline s32 signedTargetBearing(s32 dot, s32 cross) {
    if (cross < 0) {
        if (dot < 0)
            return navigationAsinAngles[-dot] + 2048;
        return 2048 - navigationAsinAngles[dot];
    }
    if (dot < 0)
        return -navigationAsinAngles[-dot] - 2048;
    return navigationAsinAngles[dot] - 2048;
}
static inline s32 targetDirectionCosine(const s16 *from, const s16 *to) {
    s32 cosine = directionDotQ12(from, to);
    s32 tableIndex = clampNavigationCosine(cosine);

    cosine = tableIndex;
    return cosine;
}

#define CROSS_Q12(a, b) ((s32)((u32)((a)[0] * (b)[1]) - (a)[1] * (b)[0]) / 4096)

static inline s32 normalizeTargetDirection(s16 *direction) {
    s32 length =
        SquareRoot0((u32)(direction[0] * direction[0]) + (u32)(direction[1] * direction[1]));
    if (length) {
        direction[0] = direction[0] * 4096 / length;
        direction[1] = direction[1] * 4096 / length;
    } else {
        direction[0] = 0;
        direction[1] = 0;
    }
    return length;
}

void buildActorTargetList(ActorUpdate *actor) {
    s16 heading[2], reverseHeading[2], direction[2];
    s32 i;

    actor->targetList = 0;
    actor->pursuitContact = 0;
    heading[0] = actor->headingX;
    heading[1] = actor->headingZ;

    for (i = gBattleState.vehicleCount - 1; i >= 0; i--) {
        ActorUpdate *candidate;
        ActorTarget *next, *previous;
        s32 dx, dz, distance, bearing, targetFacingAngle;

        if (actor == (ActorUpdate *)gBattleState.vehicles[i])
            continue;
        candidate = (ActorUpdate *)gBattleState.vehicles[i];
        if (actor->region != candidate->region)
            continue;
        if (actor->mode == 2 && candidate->mode == 2 && candidate->healthFraction < 1229)
            continue;
        if (candidate->invisibilityFrames || (actor->mode == 0 && (u8)candidate->mode < 2))
            continue;
        dx = candidate->mapPosition.point.x - actor->mapPosition.point.x;
        dz = candidate->mapPosition.point.z - actor->mapPosition.point.z;
        if (approximateDistance2D(dx, dz) >= actor->driveSettings->targetSearchRadius)
            continue;

        direction[0] = dx;
        direction[1] = dz;
        if (traceNavigationSegment(actor->region, actor->cell, actor->mapPosition.components, direction, 0))
            continue;
        distance = normalizeTargetDirection(direction);
        {
            s32 cosine = targetDirectionCosine(heading, direction);
            s32 cross = CROSS_Q12(heading, direction);
            bearing = signedTargetBearing(cosine, cross);
        }
        if (actor->pursuitTarget == (ActorUpdate *)gBattleState.vehicles[i]) {
            actor->pursuitContact = &actor->targetEntries[i];
            reverseHeading[0] = -candidate->headingX;
            reverseHeading[1] = -candidate->headingZ;
            {
                s32 cosine = targetDirectionCosine(direction, reverseHeading);
                s32 cross = CROSS_Q12(direction, reverseHeading);
                targetFacingAngle = signedTargetBearing(cosine, cross);
            }
        } else {
            targetFacingAngle = 0;
        }

        actor->targetEntries[i].actor = (ActorUpdate *)gBattleState.vehicles[i];
        actor->targetEntries[i].distance = distance;
        actor->targetEntries[i].bearing = bearing;
        actor->targetEntries[i].targetFacingAngle = targetFacingAngle;
        /* Insert before an equal distance. The roster scan runs backwards. */
        previous = 0;
        next = actor->targetList;
        while (next && next->distance < actor->targetEntries[i].distance) {
            previous = next;
            next = next->next;
        }
        if (!previous)
            actor->targetList = &actor->targetEntries[i];
        else
            previous->next = &actor->targetEntries[i];
        actor->targetEntries[i].next = next;
    }
}
