#include "actor_path.h"

s32 setActorRoamingPath(ActorUpdate *actor, s16 length) {
    s32 count;

    if (actor->node < 0) {
        goto failed;
    }

    count = findRoamingNavigationPath(actor->path, actor->node, length);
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
