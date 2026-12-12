#include "card_transfer.h"

s32 pollCardFileHeaderWrite(s32 slot, struct CardFileHeader *buffer) {
    return pollCardSectorTransfer(CARD_WRITE, (slot & 0xFF) * CARD_FILE_SECTORS + CARD_FILE_SECTORS, CARD_HEADER_SECTORS, buffer, CARD_ADVANCE_BUFFER);
}
