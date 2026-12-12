#include "gpu_queue.h"

void _ctl(u32 command) {
    *D_80080F58 = command;
    D_800D68D0[command >> 24] = (u8)command;
}
