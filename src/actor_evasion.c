#include "actor_steering.h"

StateAddress evadeActorOwner(ActorUpdate *actor) {
    NavigationSlot *forward, *left, *right;
    s16 bearing;
    StateAddress next;

    next = selectStalledRecoveryState(actor);
    if (next)
        return next;
    next = selectOffPathRecoveryState(actor);
    if (next)
        return next;
    next = updateActorPickupBehavior(actor);
    if (next)
        return next;
    next = tryTimedRoamingPath(actor);
    if (next)
        return next;

    if (actor->pursuitTarget) {
        if (actor->pursuitContact) {
            if (actor->pursuitContact->distance > actor->driveSettings->farDistance)
                return (StateAddress)pursueActorOwner;
        } else {
            if (setActorPathToNode(actor, actor->pursuitTarget->node) || chooseActorBehaviorPath(actor))
                return (StateAddress)steerActorAlongRoute;
            return 0;
        }
    } else {
        if (chooseActorBehaviorPath(actor))
            return (StateAddress)steerActorAlongRoute;
        return 0;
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
                if (actor->pursuitContact->bearing < 0)
                    actor->requestedInput[STEERING_INPUT] = -16;
                else
                    actor->requestedInput[STEERING_INPUT] = 16;
                startActorReverse(actor);
            }
            return 0;
        }

        bearing = actor->pursuitContact->bearing;
        if ((u16)(bearing + 2048) > 4096) {
            if (bearing >= 0) {
                if (left)
                    actor->requestedInput[STEERING_INPUT] = 0;
                else
                    actor->requestedInput[STEERING_INPUT] = (bearing - 4096) / 128;
            } else {
                if (!right)
                    actor->requestedInput[STEERING_INPUT] = (bearing + 4096) / 128;
                else
                    actor->requestedInput[STEERING_INPUT] = 0;
            }
        } else {
            if (bearing >= 0) {
                if (left)
                    actor->requestedInput[STEERING_INPUT] = 0;
                else
                    actor->requestedInput[STEERING_INPUT] = -16;
            } else {
                if (right)
                    actor->requestedInput[STEERING_INPUT] = 0;
                else
                    actor->requestedInput[STEERING_INPUT] = 16;
            }
        }
        if (forward) {
            if (actor->pursuitContact->distance > actor->driveSettings->nearDistance)
                return (StateAddress)pursueActorOwner;
            scaleThrottleToProbeHit(actor);
        } else {
            actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
            actor->requestedInput[BRAKE_INPUT] = 0;
        }
        return 0;
    } else {
        forward = queryReverseProbe(actor);
        if (actor->reverseFrames >= 41 || forward ||
            (u16)(actor->pursuitContact->bearing + 0x2aa) < 0x555) {
            resumeActorForwardGear(actor);
            return (StateAddress)pursueActorOwner;
        }
        return 0;
    }
}
