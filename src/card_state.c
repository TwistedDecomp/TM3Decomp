#include "card_state.h"
#include "card_icon.h"

#include "gpu_image.h"

GpuRect cardIconUploadRect = {0};
GpuRect cardPaletteUploadRect = {0};
s16 cardSectorRetryCount = 0;
s32 cardSubmitRejected = 0;
s32 cardHeaderReadResult = 0;
u32 cardDirectoryReadMask = 0;
s16 cardTransferSectorIndex = 0;
u32 cardFileHeaderReadMask = 0;
s32 cardTransferActive = 0;
s32 cardRequestIssued = 0;
s32 cardFormatState = 0;
s16 cardPort = 0;
s32 cardTransferResponsive = 0;

void resetCardTransferState(u8 port) {
    cardPort = port;
    cardFormatState = CARD_FORMAT_UNKNOWN;
    cardTransferResponsive = 0;
    cardTransferSectorIndex = 0;
    cardRequestIssued = 0;
    cardTransferActive = 0;
    cardSectorRetryCount = 0;
    cardHeaderReadResult = CARD_TRANSFER_ERROR;
    cardDirectoryReadMask = 0;
    cardFileHeaderReadMask = 0;
}

extern s32 _card_status(u16);
extern void _new_card(void);
extern s32 _card_write(u16, s32, void *);
extern s32 _card_read(u16, s32, void *);

/* The card interface consumes one 128-byte sector per request. */
static inline s32 finishTransfer(s32 result) {
    cardTransferActive = 0;
    cardTransferSectorIndex = 0;
    return result;
}

s32 pollCardSectorTransfer(s32 direction, u16 sector, u16 count, void *buffer, s32 advanceBuffer) {
    cardTransferActive = 1;
    if (cardRequestIssued) {
        if (cardSubmitRejected) {
            cardSectorRetryCount = 0;
            cardRequestIssued = 0;
        } else {
            switch (_card_status(cardPort)) {
            case 2:
            case 4:
                cardTransferResponsive = 1;
                return CARD_TRANSFER_PENDING;
            case 1:
                cardTransferResponsive = 1;
                cardSectorRetryCount = 0;
                cardRequestIssued = 0;
                ++cardTransferSectorIndex;
                if (cardTransferSectorIndex == count)
                    return finishTransfer(CARD_TRANSFER_COMPLETE);
                break;
            /* The original dispatch table covers card status values 1 through 33. */
            case 3:
            case 5 ... 33:
            default:
                cardRequestIssued = 0;
                if ((u16)++cardSectorRetryCount >= 10) {
                    cardSectorRetryCount = 0;
                    cardTransferResponsive = 0;
                    return finishTransfer(CARD_TRANSFER_ERROR);
                }
                break;
            }
        }
    }

    if (!cardRequestIssued) {
        if (advanceBuffer)
            buffer = (u8 *)buffer + cardTransferSectorIndex * CARD_SECTOR_BYTES;
        _new_card();
        if (direction == CARD_WRITE)
            cardSubmitRejected = _card_write(cardPort, sector + cardTransferSectorIndex, buffer) == 0;
        else
            cardSubmitRejected = _card_read(cardPort, sector + cardTransferSectorIndex, buffer) == 0;

        cardRequestIssued = 1;
        if (!cardSubmitRejected) {
            cardTransferResponsive = 1;
            return CARD_TRANSFER_PENDING;
        }
    }

    cardTransferResponsive = 0;
    return CARD_TRANSFER_ERROR;
}

s32 getCardFormatState(void) {
    return cardFormatState;
}

u8 *cardSlotTitle(s32 slot) {
    if (cardFileHeaderReadMask & (0x80000000u >> slot)) {
        if ((cardDirectoryEntries[slot].allocationState >> 4) == 5) {
            return cardFileHeaders[slot].title;
        }
        return 0;
    }
    return (u8 *)-1;
}

const s8 *cardSlotFilename(s32 slot) {
    u32 mask = 0x80000000u >> slot;

    if (cardDirectoryReadMask & mask) {
        if ((cardDirectoryEntries[slot].allocationState >> 4) == 5) {
            return (const s8 *)cardDirectoryEntries[slot].filenameArea;
        }
        return 0;
    }
    return (const s8 *)-1;
}
