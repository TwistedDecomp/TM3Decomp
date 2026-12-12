#include "card_transfer.h"

void writeFreeCardDirectoryEntry(s32 slot) {
    CardDirectoryEntry *base = cardDirectoryEntries;
    CardDirectoryEntry *entry = base + (slot & 0xFF);
    entry->allocationState = (entry->allocationState & 0xF) | 0xA0;
    pollCardDirectoryWrite(slot & 0xFF, entry);
}
