#include "card_transfer.h"

void writeCardHeaderSector(CardHeaderSector *buffer) {
    pollCardSectorTransfer(CARD_WRITE, 0, 1, buffer, CARD_ADVANCE_BUFFER);
}
