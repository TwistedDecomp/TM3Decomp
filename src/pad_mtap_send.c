#include "pad_alignment.h"

extern s32 _padSioChan, D_80087C6C[];
extern void (*_padFuncClrInfo)(PadPort *);

static inline u8 responseId(const volatile PadPort *port) {
    const volatile u8 *response = port->responseBuffer;
    return response[0];
}

s32 mtapSendAuto(PadPort *port) {
    PadPort *child;
    s32 i;

    if (!port->subports) {
        u8 pending = port->response38;
        if (pending) {
            if (D_80087C6C[_padSioChan] && pending != 0x43) {
                port->command = pending;
                port->response38 = 0;
            }
            return 0;
        }

        child = port->parent->subports;
        for (i = 0; i < 4; i++, child++) {
            if ((child->command == 0x43 || child->response38 == 0x43) &&
                child->commandData[0] == 1)
                return 0;
        }
    }

    if (responseId(port) == 0xF3) {
        if (!port->controllerType || (port->requestState == 0xFF && port->state != 2)) {
            goto leaveConfigMode;
        }
        if (responseId(port) == 0xF3 && port->state == 2 && port->controllerType != 8) {
            _padFuncClrInfo(port);
            return 0;
        }
    }

    switch (port->requestState) {
    case 0:
        return 0;
    case 1:
        _padCmdParaMode(port, 1);
        return 0;
    case 0xFF:
        if (port->controllerType == 8 && (child = port->subports)) {
            for (i = 0; i < 4; ++i, ++child) {
                if (child->requestState == 1) {
                    mtapSendAuto(child);
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    case 0xFE:
        if (port->state != 2) {
leaveConfigMode:
            _padCmdParaMode(port, 0);
            return 0;
        }
        port->command = 0;
        return 0;
    default:
        if (port->prepare)
            port->prepare(port);
        else
            _padSendAtLoadInfo(port);
        return 0;
    }
}
