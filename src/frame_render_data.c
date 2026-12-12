#include "frame_sync.h"
#include "entity_spawn.h"

/* The debris renderer sets the translation to the negated part position. */
Matrix debrisPartTransform __attribute__((section(".data.debris"))) = {
    { 4096, 0, 0, 0, 4096, 0, 0, 0, 4096 }, { 0, 0, 0 }
};

Matrix hudWeaponScale = { { 230, 0, 0, 0, 230, 0, 0, 0, 230 }, { 0, 0, 0 } };

/* Updated by VSyncCallback and DrawSyncCallback, consumed by the frame wait. */
volatile s32 verticalBlankCount __attribute__((section(".data"))) = 0;
volatile s32 elapsedVerticalBlanks __attribute__((section(".data"))) = 0;
volatile s32 drawSyncComplete __attribute__((section(".data"))) = 1;
