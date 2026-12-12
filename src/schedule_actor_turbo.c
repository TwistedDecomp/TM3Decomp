#include "game_random.h"
#include "actor_update.h"


void scheduleActorTurbo(ActorUpdate *actor) {
    s32 random = nextGameRandom();
    actor->turboDelay = random % actor->turboDelayRange + 4;
}
