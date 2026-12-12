#include "cd_control.h"
#include "cd_read_state.h"

void advanceCdReadSector(void) {
    volatile CdReadState *read = &cdReadState;

    read->destination += read->wordsPerSector;
    read->sectorsRemaining--;
    read->sectorNumber++;
    if (read->sectorsRemaining != 0) {
        return;
    }

    CdSyncCallback(read->savedSyncCallback);
    CdReadyCallback(read->savedReadyCallback);
    if (read->flags & 1) {
        CdDataCallback(read->savedDmaCallback);
    }
    CdControlF(CdlPause, 0);
    if (cdReadCallback != 0) {
        cdReadCallback(2, read->result);
    }
}
