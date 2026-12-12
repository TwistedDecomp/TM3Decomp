#include "game_random.h"
#include "actor_update.h"
#include "battle_state.h"


ActorUpdate *chooseEligibleActorOwner(void) {
    ActorUpdate *eligible[8];
    s32 count;
    s32 i;
    ActorUpdate *vehicle;

    count = 0;
    for (i = gBattleState.vehicleCount - 1; i >= 0; i--) {
        vehicle = (ActorUpdate *)gBattleState.vehicles[i];
        if (vehicle->mode == 1) {
            if (vehicle->pursuerCount < vehicle->pursuerLimit) {
                eligible[count] = vehicle;
                count++;
            }
        } else if (vehicle->mode == 0) {
            if (vehicle->pursuerCount == 0) {
                eligible[count] = vehicle;
                count++;
            }
        }
    }

    if (count > 0) {
        return eligible[nextGameRandom() % count];
    }
    return 0;
}
