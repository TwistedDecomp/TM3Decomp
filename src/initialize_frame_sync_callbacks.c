#include "frame_sync.h"

void initializeFrameSyncCallbacks(void) {
    verticalBlankCount = 0;
    elapsedVerticalBlanks = 0;
    drawSyncComplete = 1;
    installFrameSyncCallbacks();
}
