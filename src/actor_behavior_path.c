#include "actor_update.h"

s32 chooseActorBehaviorPath(ActorUpdate *actor) {
    ActorUpdate *candidate;

    if (actor->mode == 2 && (candidate = chooseEligibleActorOwner())) {
        if (!setActorPathToNode(actor, candidate->node))
            goto failed;
        setActorOwner(actor, candidate, 0);
        actor->behavior = ACTOR_TRACK_TARGET_NODE;
    } else {
        if (!setActorRoamingPath(actor, 15))
            goto failed;
        setActorOwner(actor, 0, 0);
        actor->behavior = ACTOR_ROAM;
    }
    return 1;

failed:
    return 0;
}
