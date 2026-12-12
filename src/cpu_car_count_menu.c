#include "cheat_codes.h"
#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char menuIntegerFormat[];
extern s32 formatGameText(char *dst, const char *format, ...);

void drawCpuCarCountMenu(u8 *buffer, s32 labelEndX, s32 rowY) {
    char numbers[8][8];
    const char *labels[8];
    s32 minimum, maximum, i;

    if (menuBattleSettings.viewportCount + menuBattleSettings.linked == 1 && !isCheatEnabled(CHEAT_ALLOW_ZERO_CPU_CARS))
        minimum = 1;
    else
        minimum = 0;
    maximum = 8 - (menuBattleSettings.viewportCount + menuBattleSettings.linked);
    for (i = 0; i < maximum - minimum + 1; ++i) {
        char *label = numbers[i];
        formatGameText(label, menuIntegerFormat, minimum + i);
        labels[i] = label;
    }
    drawMenuOptions(buffer, rowY, drawCpuCarCountMenu, maximum - minimum + 1,
                  labels, menuBattleSettings.cpuCarCount - minimum, 3, 0);
}
