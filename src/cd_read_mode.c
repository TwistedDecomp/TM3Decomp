#include "cd_read_state.h"
#include "interrupt_callbacks.h"
#include "cd_read.h"

s32 CdReadMode(s32 flags) {
    u32 previous = cdReadInterruptState.flags;
    cdReadInterruptState.flags = flags;
    return previous;
}
