/* Performs one PsyQ libpad SIO read/write exchange with timeout and baud switching. */
#include "pad_alignment.h"
#include "serial_port.h"

extern volatile SerialPort *D_80087C38;
extern volatile u32 *D_80087C34;
extern u32 D_800D8CC0, D_800D8CC4;
extern s32 chkRC2wait(void);

s32 _padSioRW(PadPort *port, s32 command) {
    volatile SerialPort *serial;
    s32 received;
    s32 baud;

    if (command < 0) {
        u8 *transfer = port->transferBuffer;
        volatile SerialPort *negativeSerial;

        received = D_80087C38->data;
        port->responseIndex = 0xFF;
        port->transferred = 1;
        *transfer = ~command;
        negativeSerial = D_80087C38;
        while (!(negativeSerial->status & 1)) {
        }
        while (!chkRC2wait()) {
        }
        D_80087C38->data = ~command;
    } else {
        baud = 0x88;
        {
            s32 id = port->responseBuffer[0];
            if ((id >> 4) == 8 && port->responseIndex >= 9)
                baud = 0x22;
        }
        D_800D8CC4 = 430;
        D_800D8CC0 = *(volatile u16 *)0x1F801120;
        while (!(D_80087C38->status & 2)) {
        }
        serial = D_80087C38;
        received = serial->data;
        serial->baud = baud;
        while (!(*D_80087C34 & 0x80)) {
            if (chkRC2wait())
                return -20;
        }
        D_80087C38->data = command;
        if (baud == 0x22) {
            volatile u32 *irq = D_80087C34;
            volatile SerialPort *s = D_80087C38;
            *irq = ~0x80U;
            s->control |= 0x10;
        }
        port->transferred++;
        port->responseBuffer[port->responseIndex] = received;
        port->responseIndex++;
    }
    return received;
}
