#include "pickup_entity.h"

void updatePickupRespawn(PickupEntity *item) {
    if (item->pickup.state == PICKUP_WAITING_TO_RESPAWN) {
        if (item->pickup.timer++ >= item->respawnTime && item->respawnTime != PICKUP_NO_RESPAWN) {
            item->pickup.state = PICKUP_AVAILABLE;
            item->pickup.timer = 0;
        }
    } else {
        item->angle += 200;
        item->angle %= 4096;
    }
}
