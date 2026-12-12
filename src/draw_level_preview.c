#include "controller_legend.h"
#include "font_data.h"
#include "campaign_level.h"
#include "menu_battle_settings.h"
#include "input_slot.h"
#include "level_preview.h"
#include "player_menu.h"
#include "text_render.h"

/* Common words resolve to the initialized menu state at link time. */
s32 menuPlayerIndex;
s32 levelPreviewAngle = 0;

void drawLevelPreview(u8 *buffer, s32 labelEndX, s32 rowY) {
    u16 buttons;

    drawGameText(campaignLevelNames[menuBattleSettings.level], &menuTextFont.font, 300, rowY,
                  (TextFrame *)buffer, &((MenuFrame *)buffer)->menuTags[1], 0x18, 1, 1);
    if (gBattleState.battleMode != 2)
        return;

    buttons = controllerInputSlots[menuPlayerIndex].inputFlags;
    if (!(buttons & 0x800))
        levelPreviewAngle += 51;
    else if (buttons & 4)
        levelPreviewAngle += 51;
    else if (buttons & 8)
        levelPreviewAngle -= 51;
    else if (buttons & 1)
        levelPreviewAngle += 12;
    else if (buttons & 2)
        levelPreviewAngle -= 12;

    levelPreviewAngle &= 0xFFF;
    renderLevelPreviewModel(buffer, levelPreviewAngle);
}
