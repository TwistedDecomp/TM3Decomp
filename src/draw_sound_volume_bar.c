#include "menu_battle_settings.h"
#include "player_menu.h"
#include "menu_primitives.h"


void drawSoundVolumeBar(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    MenuBuffer *buffer = (MenuBuffer *)renderBuffer;
    drawMenuBar(buffer, menuBattleSettings.options.soundVolume, labelEndX, rowY, &buffer->bars[0], &buffer->shadows[0]);
}
