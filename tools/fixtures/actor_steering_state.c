/* Actor state driver. Each transition test returns the next callback or zero. */
#include "actor_path.h"
#include "actor_steering.h"
#include "navigation_angle.h"

static inline s32 routeCosine(s32 value) {
    s32 clamped = value < -4096 ? -4096 : value > 4096 ? 4096 : value;
    return clamped;
}

StateAddress steerActorAlongRoute(ActorUpdate *actor) {
    StateAddress transition;
    NavigationPoint direction;
    s32 heading[2], distance, angle;
    s32 facing;
    NavigationSlot *forward, *left, *right;
    s8 behavior;
    /* Retail's frame is eight bytes larger than the used locals need. */
    NavigationPoint unused;

    transition = selectStalledRecoveryState(actor);
    if (transition) {
        return transition;
    }
    transition = selectOffPathRecoveryState(actor);
    if (transition) {
        return transition;
    }
    transition = updateActorPickupBehavior(actor);
    if (transition) {
        return transition;
    }

    behavior = actor->behavior;
    if (behavior == ACTOR_SEEK_TARGET) {
        if (actor->pursuitTarget != 0) {
            if (actor->pursuitContact != 0) {
                return (StateAddress)pursueActorOwner;
            }
            goto compute;
        }
        if (chooseActorBehaviorPath(actor) != 0) {
            return (StateAddress)steerActorAlongRoute;
        }
        return 0;
    } else if (behavior == ACTOR_TRACK_TARGET_NODE) {
        if (actor->pursuitTarget != 0) {
            if (actor->pursuitContact != 0) {
                return (StateAddress)pursueActorOwner;
            }
            refreshPursuitNodePath(actor);
            goto compute;
        }
        if (chooseActorBehaviorPath(actor) != 0) {
            return (StateAddress)steerActorAlongRoute;
        }
        return 0;
    } else if (behavior == ACTOR_ROAM) {
        ActorTarget *candidate = actor->targetList;
        for (; candidate; candidate = candidate->next) {
            ActorUpdate *target;
            if (actor->driveSettings->nearDistance >= candidate->distance)
                continue;

            target = candidate->actor;
            switch (target->mode) {
            case 0:
                if (actor->mode == 2 && !target->pursuerCount) {
                    setActorOwner(actor, candidate->actor, candidate);
                    actor->behavior = ACTOR_TRACK_TARGET_NODE;
                    return (StateAddress)pursueActorOwner;
                }
                break;
            case 1:
                if (actor->mode == 2 && target->pursuerCount < target->pursuerLimit) {
                    setActorOwner(actor, candidate->actor, candidate);
                    actor->behavior = ACTOR_TRACK_TARGET_NODE;
                    return (StateAddress)pursueActorOwner;
                }
                break;
            case 2:
                if (actor->mode == 2) {
                    if (!target->pursuerCount) {
                        setActorOwner(actor, candidate->actor, candidate);
                        actor->behavior = ACTOR_SEEK_TARGET;
                        return (StateAddress)pursueActorOwner;
                    }
                } else if (!target->pursuerCount) {
                    ActorTarget *head = actor->targetList;
                    setActorOwner(actor, head->actor, head);
                    setActorOwner(actor, candidate->actor, candidate);
                    actor->behavior = ACTOR_SEEK_TARGET;
                    return (StateAddress)pursueActorOwner;
                }
                continue;
            default:
                break;
            }
        }
    }

compute:
    actor->targetDelta[0] =
        navigationNodeAt(actor->nextNode, &navigationMap)->x - actor->mapPosition.point.x;
    actor->targetDelta[1] =
        navigationNodeAt(actor->nextNode, &navigationMap)->z - actor->mapPosition.point.z;
    {
        s32 length;
        length = SquareRoot0((u32)(actor->targetDelta[0] * actor->targetDelta[0]) +
                             (u32)(actor->targetDelta[1] * actor->targetDelta[1]));
        if (length) {
            direction.x = actor->targetDelta[0] * 4096 / length;
            direction.z = actor->targetDelta[1] * 4096 / length;
        } else {
            direction.x = 0;
            direction.z = 0;
        }
        distance = length;
    }
    if (distance > 8192) {
        actor->targetDelta[0] = direction.x * 2;
        actor->targetDelta[1] = direction.z * 2;
        distance = 8192;
    }

    if (traceNavigationSegment(actor->region, actor->cell, actor->mapPosition.components, actor->targetDelta,
                      0) != 0) {
        if (setActorPathToNode(actor, actor->path[actor->pathLength - 1]) != 0) {
            return (StateAddress)steerActorAlongRoute;
        }
        return 0;
    }

    if (distance <= navigationMap.nodes[actor->nextNode].arrivalDistance) {
        s32 next = actor->pathIndex + 1;
        if (next < actor->pathLength) {
            if (navigationMap.nodes[actor->nextNode].kind != 1 ||
                navigationMap.nodes[(u16)actor->path[next]].kind != 1) {
                actor->pathIndex = next;
                actor->nextNode = actor->path[actor->pathIndex];
                calculateActorPathSpeed(actor);
                return 0;
            }
        } else {
            chooseActorBehaviorPath(actor);
            return 0;
        }
    }

    heading[0] = actor->headingX;
    heading[1] = actor->headingZ;
    {
        s32 sine = (s32)((u32)(direction.x * heading[1]) - direction.z * heading[0]) / 4096;
        s32 tableIndex = clampNavigationCosine(sine);
        sine = tableIndex;
        if (sine < 0)
            angle = -navigationAsinAngles[-sine];
        else
            angle = navigationAsinAngles[sine];
    }
    if (actor->controls.gearIndex != VEHICLE_GEAR_REVERSE) {
        setForwardProbes(actor);
        forward = queryActorProbe(actor, FORWARD_PROBE, actor->probeIntersection);
        left = queryActorProbe(actor, LEFT_PROBE, 0);
        right = queryActorProbe(actor, RIGHT_PROBE, 0);
        if ((left && right) || (forward && actor->predictedTravel < actor->driveSettings->diagonalReach)) {
            if (actor->predictedTravel > 200) {
                actor->requestedInput[THROTTLE_INPUT] = 0;
                actor->requestedInput[BRAKE_INPUT] = 15;
                actor->requestedInput[STEERING_INPUT] = 0;
            } else {
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->reverseThrottle;
                actor->requestedInput[BRAKE_INPUT] = 0;
                if (angle >= 0)
                    actor->requestedInput[STEERING_INPUT] = -16;
                else
                    actor->requestedInput[STEERING_INPUT] = 16;
                startActorReverse(actor);
            }
        } else {
            facing = (s32)((u32)(direction.x * heading[0]) + direction.z * heading[1]) / 4096;
            facing = routeCosine(facing);
            if (facing > 0) {
                actor->requestedInput[STEERING_INPUT] = angle / 128;
                adjustActorSpeedControls(
                    actor, (s16)(distance - navigationMap.nodes[actor->nextNode].arrivalDistance));
            } else if ((u32)(angle + 682) < 1365) {
                if (actor->predictedTravel > 200) {
                    actor->requestedInput[THROTTLE_INPUT] = 0;
                    actor->requestedInput[BRAKE_INPUT] = 15;
                    actor->requestedInput[STEERING_INPUT] = 0;
                } else {
                    actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->reverseThrottle;
                    actor->requestedInput[BRAKE_INPUT] = 0;
                    if (angle >= 0)
                        actor->requestedInput[STEERING_INPUT] = 16;
                    else
                        actor->requestedInput[STEERING_INPUT] = -16;
                    startActorReverse(actor);
                }
            } else {
                if (angle >= 0)
                    actor->requestedInput[STEERING_INPUT] = 16;
                else
                    actor->requestedInput[STEERING_INPUT] = -16;
                actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
                actor->requestedInput[BRAKE_INPUT] = 0;
            }
        }
    } else {
        forward = queryReverseProbe(actor);
        facing = (s32)((u32)(direction.x * heading[0]) + direction.z * heading[1]) / 4096;
        facing = routeCosine(facing);
        if (actor->reverseFrames >= 41 || forward || (facing > 0 && angle <= 682 && angle >= -682))
            resumeActorForwardGear(actor);
    }
    return 0;
}
