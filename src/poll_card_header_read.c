#include "card_transfer.h"

s32 pollCardHeaderRead(CardHeaderSector *buffer) {
    return pollCardSectorTransfer(CARD_READ, 0, 1, buffer, CARD_ADVANCE_BUFFER);
}
