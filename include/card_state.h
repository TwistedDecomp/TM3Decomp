#ifndef TM3_CARD_STATE_H
#define TM3_CARD_STATE_H

#include "card_transfer.h"
#include "tim_image.h"

/* An unread slot returns -1 and a free slot returns NULL. */
u8 *cardSlotTitle(s32 slot);
const s8 *cardSlotFilename(s32 slot);
s32 findSettingsSaveSlot(void);
s32 pollCardContents(TexturePlacement *placements);
s32 stepCardSave(s32 slot);
void drawCardSaveTitle(u8 *name, s32 y, u8 *renderBuffer);

#endif
