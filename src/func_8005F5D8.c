#include "cd_control.h"
#include "cd_read_state.h"

extern s32 CdDataSync(s32 mode);

void CdReadBreak(void) {
    u32 *flags = &cdReadState.flags;
    CdReadState *read;

    if (*flags & 1) {
        CdDataSync(0);
    }
    read = &cdReadState;
    read->sectorsRemaining = 0;
    CdSyncCallback(cdReadState.savedSyncCallback);
    CdReadyCallback(cdReadState.savedReadyCallback);
    if (*flags & 1) {
        CdDataCallback(read->savedDmaCallback);
    }
    CdControlF(CdlPause, 0);
}
