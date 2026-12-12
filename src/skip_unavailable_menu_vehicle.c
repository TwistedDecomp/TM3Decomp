#include "cheat_codes.h"
#include "input_slot.h"

#include "menu_battle_settings.h"

void skipUnavailableMenuVehicle(s32 slot, s32 player) {
    s32 step;
    s32 *indexedWords;
    enum { CHARACTER_WORD = (u32)&((BattleState *)0)->characters / sizeof(s32) };

    if (controllerInputSlots[slot].buttons & 0x8000) {
        step = -1;
    } else {
        step = 1;
    }

    indexedWords = (s32 *)&menuBattleSettings + player;
check_option:
    if (indexedWords[CHARACTER_WORD] == 11 && isCheatEnabled(CHEAT_SELECT_SWEET_TOOTH) == 0) {
        goto advance;
    }
    if (indexedWords[CHARACTER_WORD] == 7 && isCheatEnabled(CHEAT_SELECT_MINION) == 0) {
        goto advance;
    }
    if ((u32)(indexedWords[CHARACTER_WORD] - 14) >= 2) {
        return;
    }

advance:
    indexedWords[CHARACTER_WORD] += step;
    if ((u32)indexedWords[CHARACTER_WORD] >= 16) {
        indexedWords[CHARACTER_WORD] = 0;
    }
    goto check_option;
}
