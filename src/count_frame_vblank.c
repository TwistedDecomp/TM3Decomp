// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "frame_sync.h"

void countFrameVBlank(void) {
    verticalBlankCount = verticalBlankCount + 1;
    elapsedVerticalBlanks = elapsedVerticalBlanks + 1;
}
