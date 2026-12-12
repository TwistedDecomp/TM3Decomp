#include "cheat_codes.h"

void clearCheat(s32 index) {
    CheatCode *base = cheatCodes;
    base[index].enabled = 0;
}
