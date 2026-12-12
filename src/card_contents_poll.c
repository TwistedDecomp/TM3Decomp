#include "game_random.h"
#include "card_state.h"
#include "gpu_image.h"
#include "tim_image.h"

#include "card_icon.h"

/* Small data defined with the card state. */
s32 cardPollDisabled = 0;
s32 cardHeaderReadResult, cardFormatState, cardTransferResponsive;
u32 cardDirectoryReadMask, cardFileHeaderReadMask;
GpuRect cardIconUploadRect, cardPaletteUploadRect;


static inline void updateCardFormatStatus(u16 magic) {
    if (magic == CARD_MC_SIGNATURE)
        cardFormatState = CARD_FORMATTED;
    else
        cardFormatState = CARD_UNFORMATTED;
}

/*
 * One step of reading a memory card's contents. Each call does at most one
 * card operation: the header sector first, then one directory entry, then one
 * file header, tracking the finished slots in two bit masks. When icon
 * placements are given, upload the icon and palette and randomise the animation.
 * A rejected request or exhausted retry clears both masks. Once both masks
 * are full, a fresh successful header read confirms completion.
 */
s32 pollCardContents(TexturePlacement *placements) {
    s32 slot, status, readStatus;
    const u32 allSlots = 0xFFFE0000u;
    u32 random;
    s32 animationTicks;

    if (cardPollDisabled)
        return CARD_TRANSFER_ERROR;
    if (cardHeaderReadResult != CARD_TRANSFER_COMPLETE) {
        cardHeaderReadResult = pollCardHeaderRead(&cardHeaderSector);
        if (cardHeaderReadResult == CARD_TRANSFER_COMPLETE) {
            updateCardFormatStatus(cardHeaderSector.signature);
            if (cardFormatState == CARD_FORMATTED && (cardDirectoryReadMask & allSlots) == allSlots &&
                (cardFileHeaderReadMask & allSlots) == allSlots) {
                return CARD_TRANSFER_COMPLETE;
            }
        } else {
            cardFormatState = CARD_FORMAT_UNKNOWN;
        }
    } else {
        updateCardFormatStatus(cardHeaderSector.signature);
        if (cardFormatState == CARD_UNFORMATTED) {
            cardDirectoryReadMask = 0;
            cardFileHeaderReadMask = 0;
            cardHeaderReadResult = pollCardHeaderRead(&cardHeaderSector);
        } else {
            for (slot = 0; slot < CARD_SLOT_COUNT; slot++) {
                u32 mask = 0x80000000u >> slot;

                if (!(cardDirectoryReadMask & mask)) {
                    if (pollCardDirectoryRead((u8)slot, &cardDirectoryEntries[slot]) == CARD_TRANSFER_COMPLETE)
                        cardDirectoryReadMask |= mask;
                    goto finish;
                }
            }
            for (slot = 0; slot < CARD_SLOT_COUNT; slot++) {
                u32 mask = 0x80000000u >> slot;

                if (!(cardFileHeaderReadMask & mask)) {
                    readStatus = pollCardFileHeaderRead((u8)slot, &cardFileHeaders[slot]);
                    if (readStatus == CARD_TRANSFER_COMPLETE) {
                        cardFileHeaderReadMask |= mask;
                        if (placements) {
                            cardIconUploadRect.x = (placements[slot].u >> 2) + ((placements[slot].texturePage << 6) & 0x7C0);
                            cardIconUploadRect.y = (((placements[slot].texturePage << 4) & 0x100) +
                                            ((placements[slot].texturePage >> 2) & 0x200)) + placements[slot].v;
                            cardIconUploadRect.width = 4;
                            cardIconUploadRect.height = 48;
                            LoadImage(&cardIconUploadRect, cardFileHeaders[slot].icons[0]);
                            cardPaletteUploadRect.x = (placements[slot].clut & 63) << 4;
                            cardPaletteUploadRect.y = placements[slot].clut >> 6;
                            cardPaletteUploadRect.width = 16;
                            cardPaletteUploadRect.height = 1;
                            LoadImage(&cardPaletteUploadRect, cardFileHeaders[slot].palette);
                            random = nextGameRandom();
                            animationTicks = (cardFileHeaders[slot].iconType - 0x11) * 8;
                            cardIconAnimationTicks[slot] = (s32)(animationTicks * random) >> 15;
                        }
                    }
                    goto finish;
                }
            }
            cardHeaderReadResult = pollCardHeaderRead(&cardHeaderSector);
        }
    }
finish:
    if (!cardTransferResponsive) {
        cardHeaderReadResult = CARD_TRANSFER_ERROR;
        cardDirectoryReadMask = 0;
        cardFileHeaderReadMask = 0;
    }
    status = cardHeaderReadResult;
    if (status == CARD_TRANSFER_COMPLETE)
        return CARD_TRANSFER_PENDING;
    return status;
}
