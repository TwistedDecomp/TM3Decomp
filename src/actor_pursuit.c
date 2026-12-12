#include "actor_steering.h"

StateAddress pursueActorOwner(ActorUpdate *actor) {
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
            if (actor->pursuitContact->distance < actor->driveSettings->nearDistance &&
                !actor->pursuitTarget->frozenFrames) {
                if ((u16)(actor->pursuitContact->targetFacingAngle + 0xD56) >= 0x1AAD ||
                    (u16)(actor->pursuitContact->targetFacingAngle + 0x2AA) < 0x555 ||
                    actor->pursuitContact->bearing < -actor->driveSettings->targetAngles[1] ||
                    actor->pursuitContact->bearing > actor->driveSettings->targetAngles[1])
                    return (StateAddress)evadeActorOwner;
            }
            if (actor->pursuitTarget->controls.turboActive && (u16)(actor->pursuitContact->bearing + 113) < 227)
                actor->controls.turboActive = 1;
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

        /* Brake first while moving quickly. At low travel the car can back out. */
        if ((left && right) || (forward && actor->predictedTravel < actor->driveSettings->diagonalReach)) {
            if (actor->predictedTravel >= 201) {
                actor->requestedInput[THROTTLE_INPUT] = 0;
                actor->requestedInput[BRAKE_INPUT] = 15;
                actor->requestedInput[STEERING_INPUT] = 0;
            } else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->reverseThrottle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                if (actor->pursuitContact->bearing < 0)
                    actor->requestedInput[STEERING_INPUT] = 16;
                else
                    actor->requestedInput[STEERING_INPUT] = -16;
                startActorReverse(actor);
            }
            return 0;
        }

        bearing = actor->pursuitContact->bearing;
        if ((u16)(bearing + 0x7ff) < 0xfff) {
            actor->requestedInput[STEERING_INPUT] = bearing / 128;
            if (forward) {
                scaleThrottleToProbeHit(actor);
            } else if (actor->pursuitContact->distance < actor->driveSettings->nearDistance) {
                /* A clear approach can still be close enough to request the brake. */
                actor->requestedInput[THROTTLE_INPUT] = 0;
                actor->requestedInput[BRAKE_INPUT] = 15;
            } else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
            }
        } else {
            actor->requestedInput[STEERING_INPUT] = bearing < 0 ? -16 : 16;
            if (forward)
                scaleThrottleToProbeHit(actor);
            else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
            }
        }
        return 0;
    } else {
        forward = queryReverseProbe(actor);
        if (actor->reverseFrames >= 41 || forward || (u16)(actor->pursuitContact->bearing + 0x2aa) < 0x555)
            resumeActorForwardGear(actor);
        return 0;
    }
}
