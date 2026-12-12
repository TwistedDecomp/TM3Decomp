#include "pad_alignment.h"

extern void (*_padFuncClrInfo)(PadPort *port);

void mtapRecvAuto(PadPort *port) {
    u8 *reply = port->responseBuffer;
    u8 *read;
    s32 type, previousType, state;
    s32 i;

    if ((reply[0] & 0xF0) == 0) {
        port->readBuffer[0] = 0xFF;
        port->readBuffer[1] = 0;
        port->controllerType = 0;
        port->readSize = 0;
        _padFuncClrInfo(port);
        return;
    }
    if (port != port->parent &&
        ((reply[1] != 0 && reply[1] != 0x5A) || (reply[0] >> 4) == 8)) {
        _mtapFailAuto(port, 0xFF);
        return;
    }
    reply = port->responseBuffer;
    type = reply[0] >> 4;
    read = port->readBuffer;
    previousType = port->controllerType;
    if (reply[1] == 0x5A) {
        if (previousType == 8) {
            read[0] = 0;
        } else if (type != 15) {
            reply = port->responseBuffer;
            port->controllerType = type;
            *read++ = 0;
            *read++ = *reply++;
            if (port != port->parent) {
                port->readSize = 8;
                reply++;
                for (i = 2; i < 8; ++i)
                    *read++ = *reply++;
            } else if (type == 8) {
                port->readSize = 2;
            } else {
                ((volatile PadPort *)port)->readSize = port->responseIndex;
                for (i = 2, reply++; i < ((volatile PadPort *)port)->readSize; ++i)
                    *read++ = *reply++;
            }
        }
    }
    if ((port->responseBuffer[1] == 0 && (port->requestState != 1 || port->prepare) &&
         !port->reserved50) || port->controllerType != previousType)
        _padFuncClrInfo(port);

    if (port->subports || !port->command)
        port->retryCount = 0;

    state = port->requestState;
    if (state == 0xFF)
        return;
    if ((u8)(state - 2) < 0xFC && port->responseBuffer[0] != 0xF3) {
clearPort:
        _padFuncClrInfo(port);
        return;
    }
    if (port->controllerType == 8) {
        if (port->requestState) {
            ++port->requestState;
            return;
        }
    } else if (port->requestState) {
        s32 command;
        if (port == port->parent)
            command = port->command;
        else
            command = port->response38;
        if (!command)
            return;
    }

    switch (port->requestState) {
    case 0: {
        PadPort *child = port->subports;
        if (!child && port->command)
            return;
        if (port->controllerType == 8 && child &&
            child->responseBuffer[0] == 0xFF) {
            port->state = 2;
            port->requestState = 0xFF;
            return;
        }
        port->state = 1;
        ++port->requestState;
        break;
    }
    case 1:
        port->requestIndex = 0;
        ++port->requestState;
        break;
    case 0xFE:
        port->requestState++;
        break;
    case 0xFF:
        return;
    default:
        if (port->finish)
            port->requestState += port->finish(port);
        else
            port->requestState += _padRecvAtLoadInfo(port);
        break;
    }
}
