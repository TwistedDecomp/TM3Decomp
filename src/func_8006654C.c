#include "pad_alignment.h"

s32 getPadOutgoingByte(PadPort *port, s32 multitap) {
    s32 offset = (s32)port->transferred - 3;
    s32 index;
    s32 command;

    if (multitap) {
        s32 slot = offset / 8;
        index = offset % 8 - 2;
        port = &port->subports[slot];
    } else {
        index = offset;
    }
    command = port->command;
    if (index >= 0) {
        switch (command) {
        case 0:
            if (index < 6 && !port->actuatorEnabled[index]) {
                return 0;
            }
            return index < port->actuatorDataSize ? port->actuatorData[index] : 0;
        case 0x4D:
            return index < port->commandSize ? port->commandData[index] : 0xFF;
        default:
            return index < port->commandSize ? port->commandData[index] : 0;
        }
    }
    switch (index + 2) {
    case 0:
        return command ? (u8)command : 0x42;
    case 1:
        return 0;
    default:
        return 0;
    }
}
