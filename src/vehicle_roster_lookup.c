#include "battle_state.h"
#include "battle_vehicle.h"

s32 isBattleVehicleRegistered(const void *vehicle) {
    s32 i = 0;
    BattleState *state = &gBattleState;
    s32 count = state->vehicleCount;

    if (i < count) {
        s32 limit = count;
        do {
            if (state->vehicles[i] == vehicle) {
                return 1;
            }
            ++i;
        } while (i < limit);
    }
    return 0;
}
