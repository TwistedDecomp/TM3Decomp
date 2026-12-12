#include "battle_state.h"
#include "battle_vehicle.h"

/* This mode counts all computer vehicles for every viewport. */
s32 countComputerVehicles(s32 viewport) {
    s32 i = 0, result = i;
    BattleState *state = &gBattleState;
    s32 n = state->vehicleCount;
    if (n > 0) {
        s32 count;
        s32 type;
        type = 2;
        count = n;
        do {
            if (state->vehicles[i]->mode == type) {
                result++;
            }
            i++;
        } while (i < count);
    }
    return result;
}
