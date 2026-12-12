#include "actor_steering.h"

StateAddress stepActorRecoverySequence(ActorUpdate *actor) {
    s8 val;

    if (actor->predictedTravel < ACTOR_RECOVERY_TRAVEL) {
        actor->recoveryTimer--;
        if (actor->recoveryTimer > 0) {
            return 0;
        }
        switch (actor->recoveryPhase) {
        case 0:
            actor->requestedInput[STEERING_INPUT] = 0;
            startActorReverse(actor);
            val = actor->driveSettings->reverseThrottle;
            actor->requestedInput[BRAKE_INPUT] = 0;
            goto setThrottle;
        case 1:
            actor->requestedInput[STEERING_INPUT] = 0;
            resumeActorForwardGear(actor);
            val = actor->driveSettings->throttle;
            actor->requestedInput[BRAKE_INPUT] = 0;
            goto setThrottle;
        case 2:
            actor->requestedInput[STEERING_INPUT] = -0x10;
            startActorReverse(actor);
            val = actor->driveSettings->reverseThrottle;
            actor->requestedInput[BRAKE_INPUT] = 0;
            goto setThrottle;
        case 4:
            actor->requestedInput[STEERING_INPUT] = 0x10;
            startActorReverse(actor);
            val = actor->driveSettings->reverseThrottle;
            actor->requestedInput[BRAKE_INPUT] = 0;
            goto setThrottle;
        case 3:
        case 5:
            actor->requestedInput[STEERING_INPUT] = -0x10;
            resumeActorForwardGear(actor);
            val = actor->driveSettings->throttle;
            actor->requestedInput[BRAKE_INPUT] = 0;
        setThrottle:
            actor->requestedInput[THROTTLE_INPUT] = val;
            break;
        case 6:
            actor->controls.specialAction = 0;
            break;
        case 7:
            actor->turboFrames = 0x1E;
            break;
        }
        actor->recoveryPhase++;
        if (actor->recoveryPhase >= ACTOR_RECOVERY_PHASE_COUNT) {
            actor->recoveryPhase = 0;
        }
        actor->recoveryTimer = ACTOR_RECOVERY_STEP_TICKS;
    } else {
        StateAddress saved = (StateAddress)actor->savedState;
        actor->recoveryTimer = ACTOR_RECOVERY_STEP_TICKS;
        actor->savedState = 0;
        return saved;
    }
    return 0;
}
