#include "pad_alignment.h"
#include "serial_port.h"

extern SerialPort *D_80087C38;
extern s32 D_80087C24;
extern s32 D_80087C3C;
extern s32 _padChanStop;
extern s32 _padIntExec;
extern PadPort *_padInfoDir;
extern s32 _padSioState;
extern s32 _padSioChan;
extern s32 _padTotalCurr;
extern void (*_padFuncNextPort)(s32);
extern s32 D_800D82B0[];

static inline void pollActivePorts(void) {
    s32 port = D_80087C24;

    if (port > _padChanStop) {
        return;
    }

    _padSioState = 0;
    _padSioChan = port;
    if (_padInitSioMode(&_padInfoDir[port]) == 0) {
        _padFuncNextPort(0xFFFF);
    }
    port = _padSioChan;
    _padTotalCurr = 0;
    while (port <= _padChanStop) {
        stepPadSerialTransfer(&_padInfoDir[port]);
        port = _padSioChan;
    }
    D_80087C38->baud = 0x88;
}

s32 _padIntPad(void) {
    s32 firstPort;
    SerialPort *serial = D_80087C38;

    if (serial->control & 2) {
        serial->control = 0;
    } else {
        firstPort = D_80087C24;
        D_80087C3C = 1;
        if (firstPort != 0 && D_800D82B0[0] < 150) {
            D_800D82B0[0]++;
        }

        if (_padChanStop == 0 && D_800D82B0[1] < 150) {
            D_800D82B0[1]++;
        }

        if (_padIntExec) {
            pollActivePorts();
        }
    }
    return 0;
}
