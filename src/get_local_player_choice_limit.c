#include "input_slot.h"
#include "menu_battle_settings.h"

s32 getLocalPlayerChoiceLimit(void) {
    u8 *cursor = (u8 *)&menuBattleSettings;
    s32 limit;
    s32 connected;

    if (((BattleState *)cursor)->eliminationMode == 1) {
        limit = 4;
    } else {
        limit = 2 - ((BattleState *)cursor)->linked;
    }

    connected = 0;
    cursor = (u8 *)controllerInputSlots;
    while (connected < 4) {
        if (((InputSlot *)cursor)->disconnectedFrames != 0) {
            break;
        }
        connected++;
        cursor += sizeof(InputSlot);
    }

    if (limit >= connected + 1) {
        if (connected > 0) {
            limit = connected;
        } else {
            limit = 1;
        }
    }
    return limit;
}
