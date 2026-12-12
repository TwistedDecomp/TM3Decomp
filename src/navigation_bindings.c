#include "navigation_map.h"
#include "tile_map.h"
#include "pickup_navigation.h"
#include "gte_sqrt.h"

extern char navigationSignature[];
extern MapEntry *mapEntries;
extern s32 PsyqStrcmp(const char *left, const char *right);

s32 actorNavigationLoaded = 0;
s32 D_800894CC = 0;
s32 navigationHealthPickupCount = 0;

void initializeNavigationBindings(void) {
    s32 i;

    if (!actorNavigationLoaded) {
        return;
    }
    for (i = 0; i < navigationMap.bindingCount; i++) {
        NavigationBinding *binding = &navigationMap.bindings[i];
        if (PsyqStrcmp(binding->name, mapEntries[i].name) == 0 &&
            navigationMap.bindings[i].stateCount == mapEntries[i].stateCount &&
            (navigationMap.bindings[i].slotCount > 0 || navigationMap.bindings[i].nodeCount > 0)) {
            if (navigationMap.bindings[i].index >= 0) {
                applyNavigationBindingState((s16)i, 0);
            }
        } else {
            navigationMap.bindings[i].index = -1;
        }
    }
    navigationHealthPickupCount = 0;
}

typedef struct {
    u8 bytes[sizeof(NavigationMap)];
} PackedMapHeader;
typedef struct {
    u8 bytes[sizeof(NavigationRegion)];
} PackedRegionHeader;

s32 loadNavigationMap(u8 *data) {
    u8 *cursor;
    s32 regionIndex, index, stateIndex, paddingByte;

    /* On-disc headers can start at a byte boundary. */
    *(PackedMapHeader *)&navigationMap = *(PackedMapHeader *)data;
    cursor = data + sizeof(NavigationMap);
    if (PsyqStrcmp(navigationMap.signature, navigationSignature) != 0) {
        actorNavigationLoaded = 0;
        return 0;
    }

    for (regionIndex = 0; regionIndex < navigationMap.regionCount; regionIndex++) {
        *(PackedRegionHeader *)&navigationRegions[regionIndex] = *(PackedRegionHeader *)cursor;
        cursor += sizeof(NavigationRegion);
    }
    for (regionIndex = 0; regionIndex < navigationMap.regionCount; regionIndex++) {
        NavigationRegion *region = &navigationRegions[regionIndex];
        region->points = (NavigationPoint *)cursor;
        cursor += region->pointCount * sizeof(*region->points);
        region->slots = (NavigationSlot *)cursor;
        cursor += region->slotCount * sizeof(NavigationSlot);
    }

    /* Node records precede their variable-length edge lists. */
    navigationMap.nodes = (NavigationNode *)cursor;
    cursor += navigationMap.nodeCount * sizeof(NavigationNode);
    navigationMap.edgeData = (NavigationEdge *)cursor;
    for (index = 0; index < navigationMap.nodeCount; index++) {
        navigationMap.nodes[index].edges = (NavigationEdge *)cursor;
        cursor += navigationMap.nodes[index].edgeCount * sizeof(NavigationEdge);
    }

    /* Each state stores its slot and node values in separate four-byte-aligned runs. */
    navigationMap.bindings = (NavigationBinding *)cursor;
    cursor += navigationMap.bindingCount * sizeof(NavigationBinding);
    for (index = 0; index < navigationMap.bindingCount; index++) {
        navigationMap.bindings[index].states = (NavigationState *)cursor;
        cursor += navigationMap.bindings[index].stateCount * sizeof(NavigationState);
    }
    for (index = 0; index < navigationMap.bindingCount; index++) {
        navigationMap.bindings[index].slotIndices = (NavigationSlotIndex *)cursor;
        cursor += navigationMap.bindings[index].slotCount * sizeof(NavigationSlotIndex);
        navigationMap.bindings[index].nodeIndices = (u16 *)cursor;
        cursor += (navigationMap.bindings[index].nodeCount +
                   (s16)(navigationMap.bindings[index].nodeCount % 2)) *
                  2;
        for (stateIndex = 0; stateIndex < navigationMap.bindings[index].stateCount; stateIndex++) {
            navigationMap.bindings[index].states[stateIndex].slotValues = cursor;
            cursor += navigationMap.bindings[index].slotCount;
            if (navigationMap.bindings[index].slotCount & 3) {
                for (paddingByte = 0;
                     paddingByte < 4 - (s16)(navigationMap.bindings[index].slotCount % 4);
                     ++paddingByte)
                    cursor++;
            }
            navigationMap.bindings[index].states[stateIndex].nodeValues = cursor;
            cursor += navigationMap.bindings[index].nodeCount;
            if (navigationMap.bindings[index].nodeCount & 3) {
                for (paddingByte = 0;
                     paddingByte < 4 - (s16)(navigationMap.bindings[index].nodeCount % 4);
                     ++paddingByte)
                    cursor++;
            }
        }
    }

    for (regionIndex = 0; regionIndex < navigationMap.regionCount; regionIndex++) {
        NavigationRegion *region = &navigationRegions[regionIndex];
        region->cells = (NavigationCell *)cursor;
        cursor += region->cellCount * sizeof(NavigationCell);
        for (index = 0; index < region->cellCount; index++) {
            if (region->cells[index].slotCount) {
                region->cells[index].slotIndices = (u16 *)cursor;
                cursor +=
                    (region->cells[index].slotCount + (region->cells[index].slotCount % 2)) * 2;
            } else {
                region->cells[index].slotIndices = 0;
            }
        }
        for (index = 0; index < region->cellCount; index++) {
            if (region->cells[index].nodeCount) {
                region->cells[index].nodeIndices = (u16 *)cursor;
                cursor +=
                    (region->cells[index].nodeCount + (region->cells[index].nodeCount % 2)) * 2;
            } else {
                region->cells[index].nodeIndices = 0;
            }
        }
    }
    actorNavigationLoaded = 1;
    return 1;
}

void applyNavigationBindingState(s32 index, s32 state) {
    NavigationBinding *binding;
    s16 bindingIndex = index;
    s16 stateIndex = state;
    s32 i, bindingOffset;
    NavigationBinding *bindings;

    if (!actorNavigationLoaded || bindingIndex >= navigationMap.bindingCount) {
        return;
    }
    bindingOffset = bindingIndex * (s32)sizeof(*binding);
    bindings = navigationMap.bindings;
    binding = (NavigationBinding *)(bindingOffset + (u32)bindings);
    if (stateIndex >= binding->stateCount || binding->index < 0) {
        return;
    }

    for (i = binding->slotCount - 1; i >= 0; i--) {
        NavigationRegion *regions = navigationRegions;
        u8 *values = navigationMap.bindings[bindingIndex].states[stateIndex].slotValues;
        binding = &navigationMap.bindings[bindingIndex];
        regions[binding->slotIndices[i].region].slots[binding->slotIndices[i].slot].enabled = values[i];
    }
    for (i = navigationMap.bindings[bindingIndex].nodeCount - 1; i >= 0; i--) {
        u8 *values = navigationMap.bindings[bindingIndex].states[stateIndex].nodeValues;
        u16 *indices = navigationMap.bindings[bindingIndex].nodeIndices;
        NavigationNode *nodes = navigationMap.nodes;
        nodes[indices[i]].enabled = values[i];
    }
}

s32 hasAvailableNavigationHealthPickup(void) {
    s32 i = navigationHealthPickupCount - 1;
    NavigationPickup *p;
    s32 available = PICKUP_AVAILABLE;

    if (i >= 0) {
        NavigationPickup *base = navigationHealthPickups;
        p = (NavigationPickup *)((i << 3) + (s32)base);
        do {
            i--;
            if (p->pickup->pickup.state == available) {
                return 1;
            }
            p--;
        } while (i >= 0);
    }
    return 0;
}

void registerNavigationPickup(PickupEntity *pickup) {
    s32 bestDistance;
    s32 nearest;
    s32 i;

    if (!actorNavigationLoaded) {
        return;
    }
    nearest = -1;
    bestDistance = 999999;
    for (i = navigationMap.nodeCount - 1; i >= 0; i--) {
        NavigationRegion *regions = navigationRegions;
        NavigationRegion *region = &regions[navigationMap.nodes[i].region];
        if (pickup->matrix.transform.t[1] < region->upperHeight &&
            pickup->matrix.transform.t[1] >= region->lowerHeight) {
            NavigationNode *node = &navigationMap.nodes[i];
            u32 dx = (u32)node->x - pickup->matrix.transform.t[0];
            u32 dz = (u32)node->z - pickup->matrix.transform.t[2];
            s32 distance = SquareRoot0(dx * dx + dz * dz);
            if (distance < bestDistance) {
                bestDistance = distance;
                nearest = i;
            }
        }
    }
    if (nearest >= 0) {
        NavigationPickup *slot = &navigationHealthPickups[navigationHealthPickupCount];
        slot->node = nearest;
        slot->pickup = pickup;
        navigationHealthPickupCount++;
    }
}
