#include "pad_alignment.h"

extern void (*_padFuncClrInfo)(PadPort *port);

void _mtapFailAuto(PadPort *p, s32 result) {
    PadPort *port = p;
    s32 type = port->responseBuffer[0] >> 4;
    PadPort *subports;
    u8 previousCommand;
    s32 i;

    if (port->controllerType != 8 && type == 8 && port == port->parent) {
        port->controllerType = type;
        port->readBuffer[0] = 0xFF;
        port->readBuffer[1] = 0x80;
        port->readSize = 2;
    }
    if (port->controllerType == 8 && (subports = port->subports) != 0) {
        for (i = 0; i < 4; ++i)
            _mtapFailAuto(subports++, -1);
    }

    subports = port->parent->subports;
    if (port->subports && !port->command &&
        (subports++->response38 || subports++->response38 ||
         subports++->response38 || subports++->response38)) {
        if (!port->retryCount)
            port->retryCount = 1;
        return;
    }
    subports = port->parent->subports;
    if (!port->subports && !port->response38 &&
        (port->parent->command || subports++->response38 ||
         subports++->response38 || subports++->response38 ||
         subports++->response38)) {
        if (!port->retryCount)
            port->retryCount = 1;
        return;
    }

    previousCommand = port->command;
    port->command = 0;
    port->modeInfo = (u32)port->modeInfo + 1;
    port->response39 = port->response38;
    port->response38 = previousCommand;
    if (port->requestState) {
        if (port->requestState == 1) {
            if (port->retryCount < 11 && port->controllerType != 8) {
                ++port->retryCount;
                return;
            }
            if (port->modeId) {
                if (port->retryCount < 21) {
                    ++port->retryCount;
                    return;
                }
                _padFuncClrInfo(port);
            }
            port->state = 2;
            if (port->controllerType != 8) {
                if (port->subports) {
                    port->response38 = 0;
                    port->command = 0;
                }
                port->requestState = 0xFF;
            } else {
                port->requestState = 0xFE;
            }
            return;
        }
        if (port->retryCount < 11) {
            ++port->retryCount;
            return;
        }
    }
    if (port->state) {
        port->readBuffer[0] = 0xFF;
        port->readBuffer[1] = 0;
        port->controllerType = 0;
        port->readSize = 0;
        _padFuncClrInfo(port);
    }
    if (type != 8) {
        if (port->controllerType == 8) {
            port->controllerType = 0;
            port->readBuffer[1] = 0;
        }
    } else if (port->subports) {
        port->controllerType = type;
        port->readBuffer[1] = 0x80;
    }
}
