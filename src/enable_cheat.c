#include "cheat_codes.h"

s32 enableCheat(s32 index) {
    CheatCode *base = cheatCodes;
    base[index].enabled = 1;
    return 1;
}
