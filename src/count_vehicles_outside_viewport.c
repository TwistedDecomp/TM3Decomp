#include "battle_state.h"
#include "battle_vehicle.h"

s32 countVehiclesOutsideViewport(s32 viewport) {
    s32 i = 0, count = 0;
    BattleState *battle = &gBattleState;
    s32 vehicles = battle->vehicleCount;
    if (vehicles > 0) {
        s32 end = vehicles;
        do {
            if (battle->vehicles[i]->viewport != viewport)
                count++;
            i++;
        } while (i < end);
    }
    return count;
}
