#include "pad_alignment.h"

extern void (*_padFuncClrInfo)(PadPort *pad);

s32 recvAtMainMode(PadPort *pad) {
    if (pad->sameMode != 0) {
        if (pad->requestState == 2) {
            return 1;
        }
        pad->requestState = 0xFE;
        return 0;
    }
    _padFuncClrInfo(pad);
    return 0;
}
