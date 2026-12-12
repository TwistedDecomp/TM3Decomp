#include "pad_alignment.h"
#include "pad_reply.h"

extern u8 *D_800D82C0;

s32 recvAtLoadAct(PadPort *port) {
    u8 *reply;

    switch (port->requestState) {
    case 2: {
        u8 *buf = port->responseBuffer;
        u16 mode;

        if (buf[PAD_REPLY_STATUS] || buf[PAD_REPLY_PART])
            return 0;
        port->modes[port->requestIndex] = (buf[PAD_MODE_ID_HIGH] << 8) + buf[PAD_MODE_ID_LOW];
        mode = port->modes[port->requestIndex];
        if (port->confirmationValue != mode) {
            port->confirmationValue = mode;
            return 0;
        }
        port->confirmationValue = 0;
        port->statusEB = 0;
        if (++port->requestIndex < port->modeCount)
            return 0;
        port->requestIndex = 0;
        break;
    }
    case 3: {
        Actuator *actuator;
        s32 sign;

        reply = port->responseBuffer;
        if (reply[PAD_REPLY_STATUS] || reply[PAD_REPLY_PART])
            return 0;
        actuator = port->actuators;
        actuator += port->requestIndex;
        if (actuator->function == reply[PAD_ACT_FUNCTION] &&
            actuator->subtype == (reply[PAD_ACT_SUBTYPE_AND_SIGN] & 0x7F) &&
            actuator->size == reply[PAD_ACT_SIZE] &&
            actuator->current == reply[PAD_ACT_CURRENT]) {
            sign = reply[PAD_ACT_SUBTYPE_AND_SIGN];
            if (actuator->sign == (sign >> 7)) {
                port->confirmationValue = 0;
            } else {
                port->confirmationValue = 0xFFFF;
            }
        } else {
            port->confirmationValue = 0xFFFF;
        }
        actuator->function = port->responseBuffer[PAD_ACT_FUNCTION];
        actuator->subtype = port->responseBuffer[PAD_ACT_SUBTYPE_AND_SIGN] & 0x7F;
        actuator->size = port->responseBuffer[PAD_ACT_SIZE];
        actuator->current = port->responseBuffer[PAD_ACT_CURRENT];
        sign = port->responseBuffer[PAD_ACT_SUBTYPE_AND_SIGN];
        actuator->sign = sign >> 7;
        if (port->confirmationValue)
            return 0;
        port->statusEB = 0;
        if (++port->requestIndex < port->actuatorCount)
            return 0;
        port->requestIndex = 0;
        port->requestPart = 0;
        break;
    }
    case 4: {
        PadCombination *combinations;
        PadCombination *record;
        u8 *source;
        u32 bytes;

        reply = port->responseBuffer;
        if (reply[PAD_REPLY_STATUS]) {
            port->requestPart = 0;
            return 0;
        }
        combinations = port->combinations;
        record = combinations + port->requestIndex;
        if (!port->requestPart) {
            u8 count = reply[PAD_COMBINATION_COUNT];
            u8 *indices;

            bytes = PAD_REPLY_BYTES - PAD_COMBINATION_INDICES;
            port->requestPart = count;
            record->count = count;
            source = port->responseBuffer + PAD_COMBINATION_INDICES;
            if (port->requestIndex == 0) {
                indices = (u8 *)(port->combinations + port->combinationCount);
            } else {
                indices = record[-1].indices;
                indices += (record[-1].count + 3) & ~3u;
            }
            record->indices = indices;
            D_800D82C0 = indices;
        } else {
            bytes = PAD_REPLY_BYTES - PAD_COMBINATION_CONTINUATION;
            source = reply + PAD_COMBINATION_CONTINUATION;
        }
        while (bytes-- && port->requestPart) {
            u8 **cursor;
            u8 *dst;

            if ((u32)D_800D82C0 >= (u32)(port->workspace + sizeof(port->workspace))) {
                port->requestIndex = 0;
                port->requestPart = 0;
                return 0;
            }
            if (*D_800D82C0 != *source)
                port->confirmationValue = 0xFFFF;
            cursor = &D_800D82C0;
            dst = *cursor;
            *dst = *source++;
            *cursor = dst + 1;
            port->requestPart--;
        }
        if (port->requestPart)
            return 0;
        if (port->confirmationValue) {
            port->confirmationValue = 0;
            port->requestPart = 0;
            return 0;
        }
        if (++port->requestIndex >= port->combinationCount) {
            port->state = 6;
            port->requestState = 0xFE;
            port->statusEB = 0;
            return 0;
        }
        port->requestPart = 0;
        port->statusEB = 0;
        return 0;
    }
    }
    return 1;
}
