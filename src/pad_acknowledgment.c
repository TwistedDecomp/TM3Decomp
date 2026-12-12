#include "pad_alignment.h"

s32 exchangePadAcknowledgment(PadPort *port) {
    s32 selector = 0;
    s32 reply;

    if ((port->responseBuffer[0] >> 4) == 8) {
        selector = port->command == 0;
    }
    reply = _padSioRW2(port, (u8)_padFuncGetTxd(port, selector));
    if (reply != 0x5A && reply != 0 && reply >= 0) {
        goto invalid;
    }
    return reply;

invalid:
    return -4;
}
