#include "card_transfer.h"

void writeInvalidCardSignature(void) {
    cardHeaderSector.signature = 0xFFFF;
    pollCardSectorTransfer(CARD_WRITE, 0, 1, &cardHeaderSector, CARD_ADVANCE_BUFFER);
}
