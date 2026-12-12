#include "actor_update.h"

void adjustActorSpeedControls(ActorUpdate *actor, s32 requested) {
    s32 input = requested;
    s32 initialLevel;
    s32 remainingRate;
    s32 elapsedRate;
    s32 pathSpeed;
    s32 level;
    s32 limit;

    if (actor->speedAdjustmentActive == 0) {
        if (actor->predictedTravel > (s16)requested) {
            actor->speedAdjustmentActive = 1;
            actor->initialAdjustmentLevel = actor->predictedTravel;
        } else {
            actor->requestedInput[BRAKE_INPUT] = 0;
            actor->requestedInput[THROTTLE_INPUT] = actor->driveSettings->throttle;
            return;
        }
    }

    initialLevel = actor->initialAdjustmentLevel;
    requested = (s16)input;
    if (initialLevel == requested) {
        return;
    }
    if (requested == 0) {
        return;
    }

    pathSpeed = actor->pathSpeed;
    level = actor->predictedTravel;
    remainingRate = (pathSpeed * pathSpeed - level * level) / (requested * 2);
    elapsedRate = (level * level - initialLevel * initialLevel) / ((initialLevel - requested) * 2);

    if (remainingRate + 100 < elapsedRate) {
        if (actor->controls.throttleInput > 0) {
            actor->requestedInput[THROTTLE_INPUT] = (u8)actor->controls.throttleInput - 1;
            return;
        }
        if (actor->controls.brakeInput < 15) {
            actor->requestedInput[BRAKE_INPUT] = (u8)actor->controls.brakeInput + 1;
        }
        return;
    }
    if (elapsedRate < remainingRate - 100) {
        if (actor->controls.brakeInput > 0) {
            actor->requestedInput[BRAKE_INPUT] = (u8)actor->controls.brakeInput - 1;
            return;
        }
        limit = actor->driveSettings->throttle;
        if (actor->controls.throttleInput < limit) {
            actor->requestedInput[THROTTLE_INPUT] = (u8)actor->controls.throttleInput + 1;
        }
    }
}
