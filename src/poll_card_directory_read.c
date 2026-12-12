#include "card_transfer.h"

s32 pollCardDirectoryRead(s32 slot, CardDirectoryEntry *buffer) {
    return pollCardSectorTransfer(CARD_READ, ((u8)slot) + 1, 1, buffer, CARD_ADVANCE_BUFFER);
}
