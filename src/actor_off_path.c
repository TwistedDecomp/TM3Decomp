#include "game_random.h"
#include "actor_steering.h"
#include "gte_sqrt.h"


static inline s32 pointsAlongSlot(ActorUpdate *actor, const NavigationSlot *slot) {
    u16 lastIndex = slot->lastPoint;
    u16 firstIndex = slot->firstPoint;
    NavigationPoint *points = actor->region->points;
    const NavigationPoint *last = (const NavigationPoint *)((lastIndex * sizeof(*points)) + (u32)points);
    const NavigationPoint *first = (const NavigationPoint *)((firstIndex * sizeof(*points)) + (u32)points);
    s32 x = actor->probeDelta[FORWARD_PROBE][0] * (last->x - first->x);
    s32 z = actor->probeDelta[FORWARD_PROBE][1] * (last->z - first->z);
    return (s32)((u32)x + z) > 0;
}

StateAddress steerActorOffPath(ActorUpdate *actor) {
    NavigationSlot *forward, *left, *right;
    StateAddress next;
    NavigationPoint delta;
    s32 distance, scale;

    next = selectStalledRecoveryState(actor);
    if (next)
        return next;
    if (actor->node >= 0) {
        next = (StateAddress)actor->savedState;
        actor->savedState = 0;
        return next;
    }

    if (actor->controls.gearIndex != VEHICLE_GEAR_REVERSE) {
        setForwardProbes(actor);
        forward = queryActorProbe(actor, FORWARD_PROBE, actor->probeIntersection);
        left = queryActorProbe(actor, LEFT_PROBE, 0);
        right = queryActorProbe(actor, RIGHT_PROBE, 0);

        if ((left && right) || (forward && actor->predictedTravel < actor->driveSettings->diagonalReach)) {
            if (actor->predictedTravel >= 201) {
                actor->requestedInput[THROTTLE_INPUT] = 0;
                actor->requestedInput[BRAKE_INPUT] = 15;
                actor->requestedInput[STEERING_INPUT] = 0;
            } else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->reverseThrottle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                if (!(nextGameRandom() & 1))
                    actor->requestedInput[STEERING_INPUT] = -16;
                else
                    actor->requestedInput[STEERING_INPUT] = 16;
                startActorReverse(actor);
            }
            return 0;
        }

        if (forward) {
            delta.x = actor->probeIntersection[0] - actor->mapPosition.point.x;
            delta.z = actor->probeIntersection[1] - actor->mapPosition.point.z;
            distance = SquareRoot0((u32)(delta.x * delta.x) + delta.z * delta.z);
            scale = (s32)((u32)distance << 12) / actor->predictedTravel;
            scale = scale < 0 ? 0 : scale > 4096 ? 4096 : scale;

            actor->requestedInput[THROTTLE_INPUT] =
                projectProbeComponent(actor->driveSettings->throttle, scale);
            actor->requestedInput[BRAKE_INPUT] = 0;
            if (left)
                actor->requestedInput[STEERING_INPUT] = scale / 256;
            else if (right || pointsAlongSlot(actor, forward))
                actor->requestedInput[STEERING_INPUT] = -(scale / 256);
            else
                actor->requestedInput[STEERING_INPUT] = scale / 256;
        } else {
            if (left) {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                actor->requestedInput[STEERING_INPUT] = 1;
            } else if (right) {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                actor->requestedInput[STEERING_INPUT] = -1;
            } else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                actor->requestedInput[STEERING_INPUT] = 0;
            }
        }
        return 0;
    } else {
        forward = queryReverseProbe(actor);
        if (actor->reverseFrames >= 41 || forward)
            resumeActorForwardGear(actor);
        return 0;
    }
}
