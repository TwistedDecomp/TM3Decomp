#include "octagonal_distance.h"
#include "actor_update.h"
#include "battle_state.h"


s32 hasNearbyActorInRegion(ActorUpdate *actor, struct NavigationRegion *region,
                  const NavigationPoint *position, s32 radius) {
    BattleState *battle = &gBattleState;
    s32 i;
    for (i = battle->vehicleCount - 1; i >= 0; i--) {
        ActorUpdate *other = (ActorUpdate *)battle->vehicles[i];
        if (other == actor)
            continue;
        if (other->region != region)
            continue;
        if (actor->mode == 0 && (u8)other->mode < 2)
            continue;
        if (approximateDistance2D(other->mapPosition.point.x - position->x,
                          other->mapPosition.point.z - position->z) <= radius)
            return 1;
    }
    return 0;
}
