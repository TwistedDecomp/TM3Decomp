#include "pad_alignment.h"

s32 PadInfoMode(s32 socket, s32 which, s32 idx) {
    PadPort *port = _padFuncPort2Info(socket);
    switch (which) {
    case 1:
        return port->controllerType;
    case 2:
        return port->modeId;
    case 3:
        return port->currentMode;
    case 4:
        if (idx < 0) {
            return port->modeCount;
        }
        if (idx < port->modeCount) {
            return port->modes[idx];
        }
        return 0;
    case 100:
        return port->modeInfo;
    default:
        return 0;
    }
}
