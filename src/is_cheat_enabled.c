#include "cheat_codes.h"

s32 isCheatEnabled(s32 index) {
    CheatCode *base = cheatCodes;
    return base[index].enabled;
}
