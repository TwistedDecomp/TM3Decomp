#include "pad_alignment.h"
#include "serial_port.h"

extern s32 _padSioChan, _padFixResult[];
extern volatile u32 *D_80087C34;
extern volatile SerialPort *D_80087C38;
extern void (*_padFuncClrCmdNo)(PadPort *);
extern void setRC2wait(s32 duration);
extern s32 chkRC2wait(void);
extern s32 _padClrIntSio0(void);
extern void _padWaitRXready(void);

s32 _padInitSioMode(PadPort *p0) {
    PadPort *port = p0;
    volatile SerialPort *serial = D_80087C38;

    serial->control = 0x40;
    serial->control = 0;
    serial->mode = 0x0D;
    serial->baud = 0x88;
    setRC2wait(port->controllerType == 8 ? 80 : 145);
    D_80087C38->control = _padSioChan ? 0x3003 : 0x1003;

    if (_padFixResult[_padSioChan] >= 0) {
        while (_padFixResult[_padSioChan] > 0) {
            D_80087BF4(&port->subports[--_padFixResult[_padSioChan]]);
        }
        if (_padFixResult[_padSioChan] == 0) {
            _padFixResult[_padSioChan] = -1;
            D_80087BF4(port);
            _padFuncClrCmdNo(port);
        }
    }

    serial = D_80087C38;
    if (serial->status & 0x200) {
        serial->control |= 0x10;
        if (serial->status & 0x200) {
            while (!chkRC2wait()) {
            }
            D_80087C38->data = 1;
            setRC2wait(100);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            (void)D_80087C38->data;
            setRC2wait(430);
            while (!(*D_80087C34 & 0x80)) {
                if (chkRC2wait())
                    return 0;
            }

            D_80087C38->data = 0x42;
            setRC2wait(60);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            (void)D_80087C38->data;
            setRC2wait(430);
            while (!(*D_80087C34 & 0x80)) {
                if (chkRC2wait())
                    return 0;
            }

            D_80087C38->data = 1;
            setRC2wait(60);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            (void)D_80087C38->data;
            return 0;
        }
        *D_80087C34 = ~0x80U;
    }
    if (port->reserved50 && port->command)
        return 0;
    return 1;
}