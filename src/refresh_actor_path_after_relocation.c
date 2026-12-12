#include "actor_update.h"

extern StateAddress steerActorAlongRoute(ActorUpdate *actor);

void refreshActorPathAfterRelocation(ActorUpdate *actor) {
    s32 length;

    if (actor->state == steerActorAlongRoute) {
        actor->mapPosition.point.x = actor->worldPosition[0];
        actor->mapPosition.point.z = actor->worldPosition[2];
        updateActorNavigation(actor);

        length = actor->pathLength;
        if (actor->pathIndex + 1 < length) {
            setActorPathToNode(actor, actor->path[length - 1]);
        } else {
            chooseActorBehaviorPath(actor);
        }
    }
}
