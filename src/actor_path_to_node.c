#include "actor_path.h"

s32 setActorPathToNode(ActorUpdate *actor, s16 targetNode) {
    s32 count;

    if (actor->node < 0 || targetNode < 0) {
        goto failed;
    }

    count = findTargetNavigationPath(actor->path, actor->node, targetNode);
    actor->pathLength = count;
    count = (u8)count;
    if (count == 0) {
        goto failed;
    }

    beginActorPath(actor, count);
    return 1;
failed:
    return 0;
}
