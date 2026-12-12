#include "heap_block.h"
#include "pickup_entity.h"

extern MapEntry *mapEntries;

void clearLinkedPickupList(PickupEntity *item) {
    s32 index = item->spawn->entryIndex;
    PickupEntity **pickups;

    if (index < 0)
        return;
    pickups = mapEntries[index].linkedPickups;
    if (!pickups)
        return;
    freeHeapBlock(pickups);
    index = item->spawn->entryIndex;
    mapEntries[index].linkedPickups = 0;
}
