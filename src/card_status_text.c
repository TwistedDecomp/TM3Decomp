#include "controller_legend.h"
#include "player_menu.h"
#include "font_data.h"
#include "text_render.h"
#include "card_state.h"

extern s32 canSelectCardSave(void);

extern const char menuNoMemoryCardInMemoryCardSlot1Text[];
extern const char menuPleaseInsertAMemoryCardText[];
extern const char menuMemoryCardFullDeleteAFileText[];
extern const char menuInTheHardwareMemoryCardManagerText[];
extern const char menuMemoryCardIsUnformattedText[], menuEmptyMemoryCardBlockText[], cardBlockNotReadText[];

static inline s32 nextWarningLine(s32 y, GameFont *font, s32 one) {
    s32 height = font->lineHeight;
    y += height;
    height = (u32)height >> one;
    return y + height;
}

void drawCardSaveWarnings(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    if (!canSelectCardSave()) {
        GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];
        GameFont *font = &menuTextFont.font;
        s32 flags = 0x14;
        s32 one = 1;
        s32 y = 180;
        drawGameText(menuNoMemoryCardInMemoryCardSlot1Text, font, 160, y, (TextFrame *)renderBuffer, primitives, flags, one, one);
        y = nextWarningLine(y, font, one);
        drawGameText(menuPleaseInsertAMemoryCardText, font, 160, y,
                      (TextFrame *)renderBuffer, primitives, flags, one, one);
    } else if (getCardFormatState() != CARD_UNFORMATTED && findSettingsSaveSlot() == -1) {
        GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];
        GameFont *font = &menuTextFont.font;
        s32 flags = 0x14;
        s32 one = 1;
        s32 y = 180;
        drawGameText(menuMemoryCardFullDeleteAFileText, font, 160, y, (TextFrame *)renderBuffer, primitives, flags, one, one);
        y = nextWarningLine(y, font, one);
        drawGameText(menuInTheHardwareMemoryCardManagerText, font, 160, y,
                      (TextFrame *)renderBuffer, primitives, flags, one, one);
    }
}

static inline void drawSlotMessage(const char *text, s32 x, s32 y, u8 *renderBuffer) {
    drawGameText(text, &menuTextFont.font, x, y, (TextFrame *)renderBuffer, &((MenuFrame *)renderBuffer)->menuTags[1], 0x14, 1, 1);
}

void drawCardSlotStatus(s32 x, s32 y, s32 slot, u8 *renderBuffer) {
    if (getCardFormatState() == CARD_UNFORMATTED) {
        drawSlotMessage(menuMemoryCardIsUnformattedText, x, y, renderBuffer);
    } else if (cardSlotTitle(0) == (u8 *)-1) {
        GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];
        GameFont *font = &menuTextFont.font;
        s32 flags = 0x14;
        s32 one = 1;
        drawGameText(menuNoMemoryCardInMemoryCardSlot1Text, font, x, y, (TextFrame *)renderBuffer, primitives, flags, one, one);
        drawGameText(menuPleaseInsertAMemoryCardText, font, x, nextWarningLine(y, font, one),
                      (TextFrame *)renderBuffer, primitives, flags, one, one);
    } else {
        u8 *name = cardSlotTitle(slot);
        if (!name) {
            drawSlotMessage(menuEmptyMemoryCardBlockText, x, y, renderBuffer);
        } else if (name == (u8 *)-1) {
            drawSlotMessage(cardBlockNotReadText, x, y, renderBuffer);
        } else {
            drawCardSaveTitle(name, y, renderBuffer);
        }
    }
}
