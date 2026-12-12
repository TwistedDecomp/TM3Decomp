#include "psyq_memory.h"
#include "card_transfer.h"

void fillCardWithErasedSectors(void) {
    memset(erasedCardSector, 0xFF, CARD_SECTOR_BYTES);
    pollCardSectorTransfer(CARD_WRITE, 0, CARD_TOTAL_SECTORS, erasedCardSector, CARD_REUSE_BUFFER);
}
