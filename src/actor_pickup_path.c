#include "actor_path.h"

s32 setActorPickupPath(ActorUpdate *actor) {
    s32 count;

    if (actor->node < 0) {
        return 0;
    }
    count = findPickupNavigationPath(actor->path, &actor->selectedPickupIndex, actor->node);
    actor->pathLength = count;
    count = (u8)count;
    if (count == 0) {
        return 0;
    }
    beginActorPath(actor, count);
    return 1;
}
