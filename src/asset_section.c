#include "asset_slot.h"

/* A section is empty when its start equals the next offset in the directory. */
typedef struct {
    s32 start, next;
} CarSectionOffsets;

u8 *getAssetSection(s32 character, s32 section) {
    u32 carAddress;
    const CarSectionOffsets *range;
    u32 start;
    s32 i;

    /* Retail requires the asset key to be registered. */
    for (i = 0; i < CAR_ASSET_SLOT_COUNT; i++) {
        if (carAssetSlots[i].character == character) {
            carAddress = (u32)carAssetSlots[i].car;
            break;
        }
    }
    range = (const CarSectionOffsets *)(section * sizeof(s32) + carAddress);
    start = range->start;
    if (start == range->next) {
        return 0;
    }
    return (u8 *)(start + carAddress);
}
