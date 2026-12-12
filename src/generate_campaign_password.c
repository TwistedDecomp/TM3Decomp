#include "cheat_codes.h"
#include "common.h"

extern void generatePasswordButtons(u16 *buttons, s32 value);

void generateCampaignPassword(s32 difficulty, s32 level, s32 character, u16 *buttons) {
    s32 value = character * 24 + level * 3 + difficulty;
    do {
        generatePasswordButtons(buttons, value);
        value += 0x180;
    } while (isReservedCheatPassword(buttons) != 0);
}
