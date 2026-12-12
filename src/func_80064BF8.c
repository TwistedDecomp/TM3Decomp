#include "pad_alignment.h"
#include "serial_port.h"

extern volatile u32 *D_80087C34;
extern volatile SerialPort *D_80087C38;
extern s32 _padSioState;
extern u32 D_800D8CC0[], D_800D8CC4[];
extern void setRC2wait(s32 duration);
extern s32 chkRC2wait(void);

s32 _padSioRW2(PadPort *port, s32 byte) {
    volatile SerialPort *serial;
    s32 baud;
    s32 header = port->responseBuffer[0];
    s32 received;

    if ((header >> 4) == 8 && port->responseIndex >= 9)
        baud = 0x22;
    else
        baud = 0x88;
    while (!(D_80087C38->status & 2)) {
    }
    setRC2wait(400);
    serial = D_80087C38;
    received = serial->data;
    if (port->responseIndex == 0 && (received >> 4) == 8)
        goto storeFastBaud;
    serial->baud = baud;
    goto baudStored;
storeFastBaud:
    serial->baud = 0x22;
baudStored:

    if (!(*D_80087C34 & 0x80)) {
        u32 ticks;
        u32 start = D_800D8CC0[0];
        u32 window = D_800D8CC4[0];
        do {
            ticks = *(volatile u16 *)0x1F801120 & 0xFFFF;
            if (ticks < start) {
                if (*(volatile u16 *)0x1F801128)
                    ticks += *(volatile u16 *)0x1F801128;
                else
                    ticks += 0x10000;
            }
            if (*(volatile u16 *)0x1F801124 & 0x200) {
                if (!((ticks - start) < window))
                    return -2;
            } else {
                if (!(((ticks - start) >> 3) < window))
                    return -2;
            }
        } while (!(*D_80087C34 & 0x80));
    }
    if (port->controllerType != 8 && _padSioState == 2) {
        setRC2wait(60);
        while (!chkRC2wait()) {
        }
    }

    D_80087C38->data = byte;
    if (_padSioState == 3 && received == 0x80) {
        volatile u32 *status = D_80087C34;
        volatile SerialPort *s = D_80087C38;
        *status = ~0x80U;
        s->control |= 0x10;
    }
    {
        u8 idx = port->responseIndex;
        port->transferred++;
        if (idx != 0xFF)
            port->responseBuffer[port->responseIndex] = received;
        port->responseIndex++;
    }
    return received;
}
