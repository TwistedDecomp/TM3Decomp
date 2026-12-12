#include "serial_port.h"

extern volatile u32 *D_80087C34;
extern volatile SerialPort *D_80087C38;
extern s32 chkRC2wait(void);

s32 _padClrIntSio0(void) {
    volatile u32 *interruptStatus = D_80087C34;
    volatile SerialPort *port = D_80087C38;

    *interruptStatus = ~0x80U;
    if (port->status & 0x80) {
        do {
            if (chkRC2wait())
                return 0;
        } while (D_80087C38->status & 0x80);
    }
    D_80087C38->control |= 0x10;
    return 1;
}
