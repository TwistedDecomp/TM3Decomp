#include "battle_state.h"
#include "battle_vehicle.h"
#include "entity_voice.h"


static inline void setPosition(TransformVector *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void copyPosition(TransformVector *out, const TransformVector *in) {
    s32 x = in->x, y = in->y, z = in->z;
    setPosition(out, x, y, z);
}

void registerBattleVehicle(BattleVehicle *vehicle) {
    s32 index;

    gBattleState.vehicles[gBattleState.vehicleCount] = vehicle;
    ++gBattleState.vehicleCount;
    if (vehicle->playerIndex < gBattleState.playerCount) {
        ++gBattleState.playerVehicleCount;
    } else {
        ++gBattleState.opponentVehicleCount;
    }
    index = vehicle->viewport;
    if (index < gBattleState.viewportCount) {
        if (gBattleState.battleMode == 2) {
            playerViews[index].selectedEntity = 0;
            setPosition(&playerViews[index].position, 0, 0, 0);
        } else {
            playerViews[index].viewChanged = 1;
            playerViews[index].selectedEntity = vehicle;
            copyPosition(&playerViews[index].position, &vehicle->position);
        }
        copyPosition(&playerViews[index].previous, &playerViews[index].position);
    }
}
