#include "spu_transfer.h"

s32 SpuSetTransferMode(s32 requestedMode) {
    s32 mode;
    switch (requestedMode) {
        case 0:
            mode = 0;
            break;
        case 1:
            mode = 1;
            break;
        default:
            mode = 0;
            break;
    }
    _spu_trans_mode = requestedMode;
    _spu_transMode = mode;
    return mode;
}
