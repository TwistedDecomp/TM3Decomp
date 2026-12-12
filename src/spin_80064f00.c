#include "serial_port.h"

extern volatile SerialPort *D_80087C38;

void _padWaitRXready(void) {
    volatile SerialPort *port = D_80087C38;
    while (!(port->status & 2)) {
    }
}
