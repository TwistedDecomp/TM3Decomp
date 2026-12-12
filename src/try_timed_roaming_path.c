#include "game_random.h"
#include "actor_update.h"

extern StateAddress steerActorAlongRoute(ActorUpdate *actor);

StateAddress tryTimedRoamingPath(ActorUpdate *actor) {
    s32 jitter, length;

    if ((s16)--actor->pathCountdown >= 0)
        return 0;

    jitter = nextGameRandom();
    actor->pathCountdown = (jitter % 300) / 4 + actor->pathInterval;
    length = nextGameRandom();
    if (!setActorRoamingPath(actor, (s16)(length % 4 + 2)))
        return 0;

    setActorOwner(actor, 0, 0);
    actor->behavior = ACTOR_TIMED_ROAM;
    return (StateAddress)steerActorAlongRoute;
}
