#include "actor_update.h"
#include "battle_vehicle.h"


static inline void approach(s32 *current, s32 target) {
    s32 value = *current;
    if (value < target)
        *current = value + 1;
    else if (target < value)
        *current = value - 1;
}

void updateActorState(ActorUpdate *actor) {
    s32 remaining = 20;

    if (!isBattleVehicleRegistered(actor->pursuitTarget))
        actor->pursuitTarget = 0;

    if (actor->activePhase == actor->phase) {
        buildActorTargetList(actor);
        selectVehicleCombatAction(actor);
        tickActorTurboDelay(actor);
        handleActorNavigationTrigger(actor);
        if (actor->turboFrames > 0) {
            actor->turboFrames--;
            actor->controls.turboActive = 1;
        } else {
            actor->controls.turboActive = 0;
        }

        while (remaining-- > 0) {
            ActorState next = (ActorState)actor->state(actor);
            if (!next)
                break;
            actor->state = next;
        }
    }

    /* Requests are chosen on the AI phase. Apply one step per axis every tick. */
    approach(&actor->controls.steeringInput, actor->requestedInput[STEERING_INPUT]);
    if (actor->predictedTravel >= 1001 && (u32)actor->controls.steeringInput + 9u >= 19u)
        actor->controls.rearBrakeHeld = 1;
    else
        actor->controls.rearBrakeHeld = 0;
    approach(&actor->controls.throttleInput, actor->requestedInput[THROTTLE_INPUT]);
    approach(&actor->controls.brakeInput, actor->requestedInput[BRAKE_INPUT]);
}
