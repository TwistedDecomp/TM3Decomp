#include "serial_port.h"

extern volatile SerialPort D_800D8260;
extern u32 D_80087B4C[];
extern s32 SysDeqIntRP(s32 priority, void *entry);

s32 r_sioremove(void) {
    volatile SerialPort *port = serialPort;

    serialInterruptRegisters->mask &= ~0x100;
    port->control |= 0x50;
    port->control = D_800D8260.control;
    SysDeqIntRP(3, D_80087B4C);
    serialTransmitRequest.pending = serialReceiveRequest.pending = 0;
    serialTransmitRequest.size = serialReceiveRequest.size = 0;
    return 0;
}
