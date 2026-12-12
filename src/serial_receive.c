#include "serial_port.h"

s32 beginSerialReceive(u8 *buffer, s32 size) {
    if (!serialReceiveRequest.pending) {
        serialReceiveRequest.size = size;
        serialReceiveRequest.buffer = buffer;
        serialReceiveRequest.pending = 1;
        serialPort->control |= 0x800;
        serialPort->control |= 0x20;
        return 0;
    }
    return -1;
}
