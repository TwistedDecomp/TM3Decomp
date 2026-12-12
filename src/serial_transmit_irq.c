#include "serial_port.h"

s32 checkSerialTransmitInterrupt(void) {
    if (!(serialInterruptRegisters->status & serialInterruptRegisters->mask & 0x100)) {
        return 0;
    }
    if (serialTransmitRequest.pending && (serialPort->status & 1)) {
        serialPort->control &= ~0x400;
    }
    return 1;
}
