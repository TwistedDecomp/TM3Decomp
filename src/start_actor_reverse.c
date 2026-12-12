#include "actor_steering.h"

void startActorReverse(ActorUpdate *actor) {
    actor->controls.gearIndex = VEHICLE_GEAR_REVERSE;
    actor->reverseFrames = 0;
}
