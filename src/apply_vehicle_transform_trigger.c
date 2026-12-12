#include "tracked_sound.h"
#include "actor_update.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "vehicle_health.h"
#include "player_view.h"

#include "vehicle_transform_trigger.h"
#include "entity_dispatch.h"

s32 applyVehicleTransformTrigger(BattleVehicle *vehicle, VehicleTransformTrigger *trigger) {
    Matrix transform;
    s32 idx;

    transform.t[0] = trigger->destination.x;
    transform.t[1] = trigger->destination.y;
    transform.t[2] = trigger->destination.z;
    transform.m[2] = trigger->forward.position.x;
    transform.m[5] = trigger->forward.position.y;
    transform.m[8] = trigger->forward.position.z;
    transform.m[0] = trigger->forward.position.z;
    transform.m[3] = 0;
    transform.m[6] = -trigger->forward.position.x;

    orthonormalizeRotationColumns(&transform, 2, 0);
    resetVehicleTransformAndMotion((VehicleVitals *)vehicle, &transform);

    idx = vehicle->viewport;
    if (idx < gBattleState.viewportCount) {
        playerViews[idx].viewChanged = 1;
    }

    refreshActorPathAfterRelocation((ActorUpdate *)vehicle);
    spawnEntity(ENTITY_TRACKED_SOUND, 0xB,
                SOUND_WITH_OWNER | SOUND_WITH_PITCH, vehicle, 0x640);
    return 1;
}
