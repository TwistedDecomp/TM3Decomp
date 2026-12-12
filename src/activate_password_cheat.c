// @STATE: TRUE MATCH (cont.190) — REAL PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32) + '-O2 -G 8', no recipes.

#include "cheat_codes.h"

s32 activatePasswordCheat(u16 *buttons) {
    s32 i;

    for (i = 0; (u32)i < CHEAT_CODE_COUNT; i++) {
        if (matchesEncodedCheat(buttons, cheatCodes[i].buttons)) {
            cheatCodes[i].enabled = 1;
            return i;
        }
    }
    return -1;
}
