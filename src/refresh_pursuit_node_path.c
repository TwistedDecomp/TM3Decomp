#include "actor_steering.h"

/* Follow a change of node on the actor's pursuit target. Keep the old node
 * when path selection fails, so the next steering tick can retry. */
void refreshPursuitNodePath(ActorUpdate *actor) {
    s16 previous = actor->pursuitNode;
    s16 target;

    if (previous < 0)
        return;
    target = actor->pursuitTarget->node;
    if (target < 0 || previous == target)
        return;
    if (setActorPathToNode(actor, target))
        actor->pursuitNode = actor->pursuitTarget->node;
}
