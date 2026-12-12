#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char menuInfiniteText[];
extern const char menuIntegerFormat[];

extern s32 formatGameText(char *dst, const char *format, ...);

void drawMatchEndLimitMenu(u8 *buffer, s32 labelEndX, s32 rowY) {
    char numbers[5][12];
    const char *labels[5];
    s32 value = menuBattleSettings.matchEndLimit - 2;
    s32 i;

    if (value <= 0) {
        if (menuBattleSettings.matchEndMode == MATCH_LIMIT_PLAYER_WINS)
            --value;
        if (value < 0)
            value += 100;
    }

    for (i = 0; i < 5; ++i) {
        if (value) {
            char *label = numbers[i];
            formatGameText(label, menuIntegerFormat, value);
            labels[i] = label;
        } else {
            labels[i] = menuInfiniteText;
        }

        if (++value >= 100)
            value = 0;
        if (value == 0 && menuBattleSettings.matchEndMode == MATCH_LIMIT_PLAYER_WINS)
            value = 1;
    }

    drawMenuOptions(buffer, rowY, drawMatchEndLimitMenu, 5, labels, 2, 3, 0);
}
