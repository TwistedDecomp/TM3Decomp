#include "cheat_codes.h"

s32 isReservedCheatPassword(u16 *buttons) {
    u32 i;
    CheatCode *entry;
    i = 0;
    entry = cheatCodes;
    for (; i < CHEAT_CODE_COUNT; i++, entry++) {
        if (matchesEncodedCheat(buttons, entry->buttons)) {
            return 1;
        }
    }
    return 0;
}
