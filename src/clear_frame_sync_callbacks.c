#include "frame_sync.h"
#include "interrupt_callbacks.h"
#include "draw_sync.h"

void clearFrameSyncCallbacks(void) {
    VSyncCallback(0);
    DrawSyncCallback(0);
}
