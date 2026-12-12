#include "serial_port.h"

s32 beginSerialTransmit(u8 *buffer, s32 size) {
    if (!serialTransmitRequest.pending) {
        serialTransmitRequest.size = size;
        serialTransmitRequest.buffer = buffer;
        serialTransmitRequest.pending = 1;
        serialTransmitRequest.status = serialPort->status & 0x80;
        serialPort->control |= 0x400;
        return 0;
    }
    return -1;
}
