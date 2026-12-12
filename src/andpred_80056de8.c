#include "pad_bios.h"

s32 _IsVSync(void) {
    if (!(intc[1] & 1) || !(intc[0] & 1))
        return 0;
    return 1;
}
