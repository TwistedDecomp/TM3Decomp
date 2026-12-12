#include "actor_update.h"

StateAddress selectStalledRecoveryState(ActorUpdate *actor) {
    if (actor->frozenFrames)
        return 0;

    if (actor->predictedTravel < ACTOR_RECOVERY_TRAVEL) {
        s16 ticks = (u16)actor->recoveryTimer - 1;
        actor->recoveryTimer = ticks;
        if (ticks <= 0) {
            actor->recoveryTimer = 0;
            if (!actor->savedState)
                actor->savedState = actor->state;
            return (StateAddress)stepActorRecoverySequence;
        }
    } else if (actor->recoveryTimer < ACTOR_RECOVERY_TIMER_MAX) {
        s16 ticks = (u16)actor->recoveryTimer + 1;
        actor->recoveryTimer = ticks;
        if (ticks == ACTOR_RECOVERY_TIMER_MAX)
            actor->recoveryPhase = 0;
    }

    return 0;
}
