#include "menu_battle_settings.h"
#include "controller_legend.h"
#include "draw_sync.h"

extern void setMenuDisplayPosition(s32 x, s32 y);

void previewMenuDithering(s32 dither) {
    BattleState *battle, *menu;
    RenderBuffer *buffers;
    s32 saved;

    DrawSync(0);
    battle = &gBattleState;
    saved = battle->options.drawDither;
    buffers = renderBuffers;
    battle->options.drawDither = dither;
    configureViewportBuffers(buffers);
    menu = &menuBattleSettings;
    setMenuDisplayPosition(menu->options.screenX, menu->options.screenY);
    battle->options.drawDither = saved;
}
