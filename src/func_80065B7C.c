#include "pad_alignment.h"

extern s32 _padSioChan;
extern s32 D_80087C24;
extern s32 D_80087C10;
extern void (*D_80087C04)(void);
extern void (*D_80087C00)(void);
extern s32 D_80087C54;

s32 sendPadCommandByte(PadPort *port) {
    if (_padSioChan == D_80087C24) {
        if (D_80087C10 != 0) {
            D_80087C04();
            D_80087C00();
        }
    }

    if (D_80087C54 != 0) {
        D_80087BEC(port->subports);
        D_80087BEC(port->subports + 1);
    }

    if (((volatile PadPort *)port)->command != 0) {
        return _padSioRW2(port, port->command);
    }
    return _padSioRW2(port, 0x42);
}
