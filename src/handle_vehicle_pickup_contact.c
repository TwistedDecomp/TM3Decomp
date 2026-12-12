#include "tracked_sound.h"
#include "pickup.h"
#include "entity_spawn.h"

s32 handleVehiclePickupContact(u8 *entity, Pickup *pickup) {
    PickupAction *actions;
    s32 kind;

    if (pickup->state != PICKUP_AVAILABLE) {
        return 0;
    }
    actions = pickupActions;
    kind = pickup->kind;
    if (actions[kind].collect(entity, pickup)) {
        spawnEntity(ENTITY_TRACKED_SOUND, 5,
                    SOUND_WITH_OWNER | SOUND_WITH_PITCH, entity, 0x7D0);
        pickup->state = PICKUP_WAITING_TO_RESPAWN;
        pickup->timer = 0;
    }
    return 1;
}
