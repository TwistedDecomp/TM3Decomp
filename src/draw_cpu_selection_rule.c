#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *worldRepeatChoices[];

void drawCpuSelectionRule(u8 *buffer, s32 labelEndX, s32 rowY) {
    s32 enabled = hasConfiguredCpuCars();
    drawMenuOptions(buffer, rowY, drawCpuSelectionRule, 3, worldRepeatChoices, menuBattleSettings.cpuSelectionRule, 0, enabled == 0);
}
