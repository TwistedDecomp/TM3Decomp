#include "frame_sync.h"
#include "interrupt_callbacks.h"
#include "draw_sync.h"

void installFrameSyncCallbacks(void) {
    VSyncCallback(countFrameVBlank);
    DrawSyncCallback(markFrameDrawComplete);
}
