#include "actor_steering.h"

void resumeActorForwardGear(ActorUpdate *actor) {
    actor->controls.gearIndex = VEHICLE_GEAR_FIRST;
}
