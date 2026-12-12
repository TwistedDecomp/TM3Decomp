#include "controller_legend.h"
#include "tim_image.h"
#include "player_menu.h"
#include "font_data.h"
#include "card_icon.h"
#include "text_render.h"
#include "card_state.h"
s32 selectedCardSlot = 0;
s32 cardFormatPollCount = 0;
extern void drawCardSlotStatus(s32, s32, s32, u8 *);

void drawOverwriteBlockPreview(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    drawCardSlotIcon(0x90, 0x40, selectedCardSlot, 0x20, 0x20,
                  terrainTexturePlacements + CARD_ICON_FIRST_PLACEMENT, *(s32 *)renderBuffer,
                  &((MenuFrame *)renderBuffer)->menuTags[1]);
    drawCardSlotStatus(0xA0, 0xA0, selectedCardSlot, renderBuffer);
}

void resetCardBlockSelection(void) {
    selectedCardSlot = 0;
}

extern const char cardSettingsFilename[];
extern const char menuInsufficientFreeBlocksText[];

extern s32 PsyqStrncmp(const s8 *a, const s8 *b, s32 length);

void drawCardBlockMenu(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];

    drawCardSlotGrid(0x58, 0x3C, 5, 0x10, 0x10, selectedCardSlot,
                  terrainTexturePlacements + CARD_ICON_FIRST_PLACEMENT, *(s32 *)renderBuffer, (GpuTag *)primitives);

    if (cardSlotTitle(0) != (u8 *)-1) {
        s32 slot = findSettingsSaveSlot();
        if (slot != -1) {
            const s8 *name = cardSlotFilename(slot);
            if (PsyqStrncmp((const s8 *)cardSettingsFilename, name, 18) != 0) {
                goto drawSlot;
            }
        }
        {
            GameFont *font = &menuTextFont.font;
            u32 height = font->lineHeight;
            s32 one = 1;
            drawGameText(menuInsufficientFreeBlocksText, font, labelEndX,
                          160 - (height + (height >> one)), (TextFrame *)renderBuffer, primitives, 0x14, one, one);
        }
    }
drawSlot:
    drawCardSlotStatus(0xA0, 0xA0, selectedCardSlot, renderBuffer);
}
