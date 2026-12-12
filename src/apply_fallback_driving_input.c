#include "actor_update.h"

void applyFallbackDrivingInput(ActorUpdate *actor) {
    actor->controls.brakeInput = 0;
    actor->controls.throttleInput = 7;
    actor->controls.steeringInput = 0;
}
