#include "player_menu.h"
#include "menu_battle_settings.h"

extern const char menuIntegerFormat[];
extern s32 formatGameText(char *dst, const char *format, ...);

void drawPlayerCountMenu(u8 *buffer, s32 labelEndX, s32 rowY) {
    char numbers[4][8];
    const char *labels[4];
    s32 count = getLocalPlayerChoiceLimit();
    s32 i;
    for (i = 0; i < count; i++) {
        char *label = numbers[i];
        formatGameText(label, menuIntegerFormat, i + 1);
        labels[i] = label;
    }
    drawMenuOptions(buffer, rowY, drawPlayerCountMenu, count, labels, menuBattleSettings.viewportCount - 1, 3, 0);
}
