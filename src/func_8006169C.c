#include "kernel_events.h"
#include "spu_transfer.h"

extern s32 _spu_inTransfer;

s32 SpuIsTransferCompleted(s32 arg) {
    s32 r;

    if (_spu_trans_mode == 1) {
        return 1;
    }
    if (_spu_inTransfer == 1) {
        return 1;
    }

    r = TestEvent(_spu_EVdma);
    if (arg == 1) {
        if (r == 0) {
            do {
                r = TestEvent(_spu_EVdma);
            } while (r == 0);
        }
        r = 1;
    } else {
        if (r != 1) {
            return r;
        }
    }
    _spu_inTransfer = r;
    return r;
}
