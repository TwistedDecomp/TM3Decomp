#include "menu_battle_settings.h"
#include "input_slot.h"

extern void applyMenuCdVolume(s32);
void updateMusicVolumeChoice(void) {
    if (controllerInputSlots[0].inputFlags & 0x2000) {
        if (menuBattleSettings.options.cdVolume < 16) {
            menuBattleSettings.options.cdVolume++;
        }
    }
    if (controllerInputSlots[0].inputFlags & 0x8000) {
        if (menuBattleSettings.options.cdVolume > 0) {
            menuBattleSettings.options.cdVolume--;
        }
    }
    applyMenuCdVolume(menuBattleSettings.options.cdVolume);
}
