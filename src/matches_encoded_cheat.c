// @STATE: TRUE MATCH (cont.190) — REAL PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32) + '-O2 -G 8', no recipes.
#include "cheat_codes.h"

s32 matchesEncodedCheat(u16 *buttons, volatile u16 *encoded) {
    u16 *input;
    u16 word;
    s32 result;

    input = buttons;
    word = *input;
    if (word == 0) {
        goto checkEncodedEnd;
    }
    do {
        if (*encoded == 0) {
            goto checkInputEnd;
        }
        if ((((word & 0xAAAA) >> 1) | ((word & 0x5555) << 1)) != *encoded) {
            goto checkInputEnd;
        }
        input++;
        word = *input;
        encoded++;
    } while (word != 0);

checkInputEnd:
    if (*input != 0) {
        return 0;
    }
checkEncodedEnd:
    word = *encoded;
    result = 1;
    if (word != 0) {
        result = (word = 0);
    }
    return result;
}
