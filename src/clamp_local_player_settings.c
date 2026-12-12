#include "input_slot.h"
#include "menu_battle_settings.h"


void clampLocalPlayerSettings(void) {
    s32 limit;
    s32 slot;

    if (menuBattleSettings.eliminationMode == 1) {
        limit = 4;
    } else {
        if (menuBattleSettings.linked >= 2) {
            menuBattleSettings.linked = 1;
        }
        limit = 2 - menuBattleSettings.linked;
    }

    if (limit <= 0) {
        limit = 1;
    }
    if (limit < menuBattleSettings.viewportCount) {
        menuBattleSettings.viewportCount = limit;
    }

    for (slot = 0; slot < 4; slot++) {
        if (controllerInputSlots[slot].disconnectedFrames != 0) {
            break;
        }
    }
    if (menuBattleSettings.viewportCount >= slot + 1) {
        if (slot > 0) {
            menuBattleSettings.viewportCount = slot;
        } else {
            menuBattleSettings.viewportCount = 1;
        }
    }

    if (menuBattleSettings.eliminationMode == 1 && menuBattleSettings.viewportCount + menuBattleSettings.linked >= 2) {
        menuBattleSettings.cpuCarCount = 0;
    }
}
