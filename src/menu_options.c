#include "controller_legend.h"
#include "font_data.h"
#include "player_menu.h"
#include "text_render.h"

extern s32 isSelectedMenuDrawCallback(MenuDrawFunction *callback);
extern void drawMenuOptionPanel(u8 *buffer, u8 *head, u8 *font, s32 y, s32 count,
                          const char *const *labels, s32 selection, s32 flags);

void drawMenuOptions(u8 *buffer, s32 y, MenuDrawFunction *callback,
                   s32 count, const char *const *labels, s32 selection, s32 flags, s32 style) {
    if (isSelectedMenuDrawCallback(callback)) {
        if (flags & 2) {
            y += menuTextFont.font.height >> 1;
        } else {
            y -= 2;
        }
        drawMenuOptionPanel(buffer, (u8 *)&((MenuFrame *)buffer)->menuTags[0], (u8 *)&menuTextFont.font, y, count, labels, selection, flags);
    } else if (selection >= 0) {
        if (style & 1) {
            drawGameText(labels[selection], &menuTextFont.font, 300, y, (TextFrame *)buffer, &((MenuFrame *)buffer)->menuTags[1],
                          0xB, 63, 63, 63);
        } else {
            drawGameText(labels[selection], &menuTextFont.font, 300, y, (TextFrame *)buffer, &((MenuFrame *)buffer)->menuTags[1],
                          0x18, 1, 1);
        }
    }
}
