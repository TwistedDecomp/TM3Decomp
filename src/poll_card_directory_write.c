#include "card_transfer.h"

s32 pollCardDirectoryWrite(s32 slot, CardDirectoryEntry *buffer) {
    return pollCardSectorTransfer(CARD_WRITE, ((u8)slot) + 1, 1, buffer, CARD_ADVANCE_BUFFER);
}
