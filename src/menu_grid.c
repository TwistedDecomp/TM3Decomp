#include "entity_spawn.h"
#include "input_slot.h"
#include "player_menu.h"

s32 moveMenuGridSelection(s32 slot, s32 selection, s32 count, s32 stride) {
    s32 previousRow, nextRow, previousColumn, nextColumn;

    if (stride >= 0) {
        previousRow = 0x1000;
        nextRow = 0x4000;
        previousColumn = 0x8000;
        nextColumn = 0x2000;
    } else {
        previousRow = 0x8000;
        nextRow = 0x2000;
        previousColumn = 0x1000;
        nextColumn = 0x4000;
        stride = -stride;
        stride = (count + (stride - 1)) / stride;
    }

    if (controllerInputSlots[slot].buttons & previousColumn) {
        if (selection % stride == 0) {
            s32 previous = selection - 1;
            s32 end = previous + stride;
            s32 last = count - 1;
            s32 delta = end - last;
            /* Clamp the row end to the last occupied cell. */
            selection = (delta & (delta >> 31)) + last;
        } else {
            --selection;
        }
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    if (controllerInputSlots[slot].buttons & nextColumn) {
        if ((selection + 1) % stride == 0 || selection == count - 1)
            selection -= selection % stride;
        else
            ++selection;
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    if (controllerInputSlots[slot].buttons & previousRow) {
        if (selection / stride == 0) {
            do {
                selection += stride;
            } while (selection <= count - 1);
        }
        selection -= stride;
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    if (controllerInputSlots[slot].buttons & nextRow) {
        selection += stride;
        if (selection > count - 1)
            selection %= stride;
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    return selection;
}
