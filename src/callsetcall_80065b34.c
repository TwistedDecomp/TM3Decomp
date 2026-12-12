#include "pad_alignment.h"

extern s32 D_80087C54;

s32 beginPadSerialExchange(PadPort *port) {
    D_80087C54 = D_80087BEC(port);
    port->responseBuffer[0] = 0;
    return _padSioRW(port, -2);
}
