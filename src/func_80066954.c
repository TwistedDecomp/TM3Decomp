#include "pad_alignment.h"

extern PadPort D_800D8360[];
extern s32 _padModeMtap;

PadPort *resolvePadPort(u32 socket) {
    PadPort *port;

    port = D_800D8360;
    if (socket & 0xF0) {
        ++port;
    }
    if (_padModeMtap != 0) {
        if ((port->controllerType == 8 && (socket & 0xF) == 0) || (socket & 3) != 0) {
            port = &port->subports[socket & 3];
        }
    }
    return port;
}
