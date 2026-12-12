#include "menu_battle_settings.h"
#include "player_menu.h"
#include "menu_primitives.h"


void drawMusicVolumeBar(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    MenuBuffer *buffer = (MenuBuffer *)renderBuffer;
    drawMenuBar(buffer, menuBattleSettings.options.cdVolume, labelEndX, rowY, &buffer->bars[1], &buffer->shadows[1]);
}
