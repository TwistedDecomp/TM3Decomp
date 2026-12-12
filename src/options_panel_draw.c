#include "battle_state.h"
#include "font_packets.h"
#include "text_render.h"

enum {
    MENU_OPTIONS_HORIZONTAL = 1,
    MENU_OPTIONS_CENTER_VERTICALLY = 2
};

typedef struct {
    GpuTag tag;
    u32 color;
    s16 x, y, width, height;
} MenuTile;

typedef struct {
    u8 reserved[0x20CE4];
    MenuTile border[4];
    MenuTile panel, shadow;
} OptionPanelBuffer;

extern u16 viewportWidth;
/* Defined in player_menu.c. */
u32 optionsPanelPulseAngle;
extern s32 rsin(s32 angle);

static inline void placeOptionBorders(OptionPanelBuffer *buffer) {
    buffer->shadow.x = buffer->panel.x + 5;
    buffer->shadow.y = buffer->panel.y + 5;
    buffer->shadow.width = buffer->panel.width + 2;
    buffer->shadow.height = buffer->panel.height + 2;
    buffer->border[0].x = buffer->panel.x - 1;
    buffer->border[0].y = buffer->panel.y - 1;
    buffer->border[0].width = buffer->panel.width + 2;
    buffer->border[0].height = 1;
    buffer->border[1].x = buffer->panel.x + buffer->panel.width;
    buffer->border[1].y = buffer->panel.y - 1;
    buffer->border[1].width = 1;
    buffer->border[1].height = buffer->panel.height + 2;
    buffer->border[2].x = buffer->panel.x - 1;
    buffer->border[2].y = buffer->panel.y + buffer->panel.height;
    buffer->border[2].width = buffer->panel.width + 2;
    buffer->border[2].height = 1;
    buffer->border[3].x = buffer->panel.x - 1;
    buffer->border[3].y = buffer->panel.y - 1;
    buffer->border[3].width = 1;
    buffer->border[3].height = buffer->panel.height + 2;
}

/*
 * Size a panel to fit the option labels, laid out in a row or a column, place
 * it against the right edge of the screen, and draw it with its border, its
 * shadow and the labels. The selected label pulses.
 */
static inline void drawOptionsPanel(OptionPanelBuffer *buffer, GpuTag *head, const GameFont *metrics, s32 y,
                                    s32 count, const char *const *labels, s32 selected, s32 flags) {
    s32 measured = 0;
    s32 xOffset, yOffset;
    s32 pulse, i, border;

    for (i = 0; i < count; ++i) {
        s32 width = measureGameText(metrics, labels[i]);
        if (flags & MENU_OPTIONS_HORIZONTAL)
            measured += (u32)width;
        else if (width > measured)
            measured = width;
    }
    buffer->panel.width = 8;
    buffer->panel.height = 4;
    if (flags & MENU_OPTIONS_HORIZONTAL) {
        buffer->panel.width += measured + count * 7 - 7;
        buffer->panel.height += metrics->lineHeight;
    } else {
        buffer->panel.width += measured;
        buffer->panel.height += count * (metrics->lineHeight + 5) - 5;
    }
    buffer->panel.width += 8;
    buffer->panel.height += 4;
    if (flags & MENU_OPTIONS_CENTER_VERTICALLY)
        y = (u32)y - (buffer->panel.height + 2) / 2;
    /* The screen width is added only when the panel would start left of the screen. */
    buffer->panel.x = -20 - buffer->panel.width < 0 ? viewportWidth - 20 - buffer->panel.width
                                                    : -20 - buffer->panel.width;
    /* Keep the bottom edge above line 202. */
    buffer->panel.y = y + 1 + buffer->panel.height < 202 ? y + 1 : 200 - buffer->panel.height;

    placeOptionBorders(buffer);
    /* The pulse runs faster in the menus than in a battle. */
    optionsPanelPulseAngle = gBattleState.battleMode == 2 ? optionsPanelPulseAngle + 0x199 : optionsPanelPulseAngle + 0x111;
    yOffset = 0;
    pulse = rsin(optionsPanelPulseAngle) / 2 + 4096;
    xOffset = 0;
    for (i = 0; i < count; ++i) {
        s32 red, green, blue;
        if (i == selected) {
            green = (pulse * 127) >> 12;
            red = green;
            blue = green;
        } else {
            red = 35;
            green = 40;
            blue = 45;
        }
        drawGameText(labels[i], metrics, buffer->panel.x + 8 + xOffset, buffer->panel.y + 4 + yOffset,
                      (TextFrame *)buffer, head, TEXT_COLOR, red, green, blue, 0, 0);
        if (flags & MENU_OPTIONS_HORIZONTAL)
            xOffset += 7 + measureGameText(metrics, labels[i]);
        else
            yOffset += 5 + metrics->lineHeight;
    }

    for (border = 0; border < 4; ++border)
        gpuLinkPacket(head, &buffer->border[border].tag);
    gpuLinkPacket(head, &buffer->panel.tag);
    gpuLinkPacket(head, &buffer->shadow.tag);
}

void drawMenuOptionPanel(u8 *frame, u8 *orderingTable, u8 *font, s32 y,
                   s32 count, const char *const *labels, s32 selected, s32 flags) {
    drawOptionsPanel((OptionPanelBuffer *)frame, (GpuTag *)orderingTable, (const GameFont *)font,
                     y, count, labels, selected, flags);
}
