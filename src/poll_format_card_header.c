#include "card_transfer.h"

s32 pollFormatCardHeader(void) {
    CardHeaderSector *header = &cardHeaderSector;

    cardHeaderSector.signature = CARD_MC_SIGNATURE;
    header->checksum = 0xE;
    return pollCardSectorTransfer(CARD_WRITE, 0, 1, header, CARD_ADVANCE_BUFFER);
}
