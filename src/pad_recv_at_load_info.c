#include "pad_alignment.h"
#include "pad_reply.h"

extern void (*_padFuncClrInfo)(PadPort *port);

s32 _padRecvAtLoadInfo(PadPort *port) {
    switch (port->requestState) {
    case 2: {
        const u8 *reply = port->responseBuffer;

        if (reply[PAD_CAP_STATUS] != 0)
            return 0;
        if (port->modeCount == reply[PAD_CAP_MODE_COUNT] &&
            port->currentMode == reply[PAD_CAP_CURRENT_MODE] &&
            port->actuatorCount == reply[PAD_CAP_ACTUATOR_COUNT] &&
            port->combinationCount == reply[PAD_CAP_COMBINATION_COUNT]) {
            port->confirmationValue = 0;
        } else {
            port->confirmationValue = 0xFFFF;
        }
        port->modeCount = port->responseBuffer[PAD_CAP_MODE_COUNT];
        port->currentMode = port->responseBuffer[PAD_CAP_CURRENT_MODE];
        port->modeId = 0;
        port->actuatorCount = port->responseBuffer[PAD_CAP_ACTUATOR_COUNT];
        port->combinationCount = port->responseBuffer[PAD_CAP_COMBINATION_COUNT];
        port->combinationStorageBytes = 0;
        if (port->confirmationValue != 0)
            return 0;
        port->statusEB = 0;
        break;
    }
    case 3: {
        const u8 *reply = port->responseBuffer;
        s32 modeId;

        if (reply[PAD_REPLY_STATUS] || reply[PAD_REPLY_PART])
            return 0;
        modeId = reply[PAD_MODE_ID_LOW] + (reply[PAD_MODE_ID_HIGH] << 8);
        port->modeId = modeId;
        if (port->confirmationValue != (u16)modeId) {
            port->confirmationValue = modeId;
            return 0;
        }
        port->confirmationValue = 0xFFFF;
        port->statusEB = 0;
        port->requestIndex = 0;
        break;
    }
    case 4: {
        const u8 *reply = port->responseBuffer;

        if (reply[PAD_REPLY_STATUS] || reply[PAD_REPLY_PART])
            return 0;
        {
            s32 bytes = port->combinationStorageBytes + (s32)sizeof(*port->combinations);
            s32 count = port->requestIndex + 1;
            bytes += (reply[PAD_COMBINATION_COUNT] + 3) & 0x1FC;
            port->requestIndex = count;
            port->combinationStorageBytes = bytes;
            if ((u8)count < port->combinationCount)
                return 0;
        }
        if (_padGetActSize(port) > (s32)sizeof(port->workspace)) {
            _padFuncClrInfo(port);
            port->requestState = 0xFE;
            port->state = 2;
        } else if (port->confirmationValue != port->combinationStorageBytes) {
            port->confirmationValue = port->combinationStorageBytes;
            port->requestIndex = 0;
            port->combinationStorageBytes = 0;
            return 0;
        } else {
            port->confirmationValue = 0;
            port->statusEB = 0;
            port->requestState = 0xFF;
            _padLoadActInfo(port, port->workspace);
            port->requestState = 2;
        }
        return 0;
    }
    }
    return 1;
}
