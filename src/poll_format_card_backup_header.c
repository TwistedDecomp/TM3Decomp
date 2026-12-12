#include "card_transfer.h"

s32 pollFormatCardBackupHeader(void) {
    CardHeaderSector *header = &cardHeaderSector;

    cardHeaderSector.signature = CARD_MC_SIGNATURE;
    header->checksum = 0xE;
    return pollCardSectorTransfer(CARD_WRITE, CARD_BACKUP_HEADER_SECTOR, 1, header, CARD_ADVANCE_BUFFER);
}
