#include "pad_alignment.h"
#include "serial_port.h"

extern void (*_padFuncCurrLimit)(PadPort *port);
extern void (*_padFuncClrCmdNo)(PadPort *port);
extern void (*_padFuncNextPort)(s32 value);
extern s32 _padModeMtap, _padSioChan, D_80087C4C;
extern s32 _padFixResult[2];
extern PadPort *_padInfoDir;
extern SerialPort *D_80087C50;

extern void setRC2wait(s32 delay);
extern s32 _padClrIntSio0(void);
extern void _padWaitRXready(void);

s32 transferPadResponseBytes(PadPort *p0) {
    PadPort *port = p0;
    s32 multitap = 0;
    s32 index, reply, other;
    PadPort *selected;

    _padFuncCurrLimit(port);
    if (_padModeMtap) {
        s32 header = port->responseBuffer[0];
        if ((header >> 4) == 8)
            multitap = (port->command == 0);
    }
    if (multitap) {
        for (index = -1; index < 4; index++) {
            if (--D_80087C4C <= 0)
                break;
            if (index >= 0)
                _padFuncCurrLimit(&port->subports[index]);
            reply = _padSioRW2(port, (u8)_padFuncGetTxd(port, 1));
            if (reply < 0)
                return reply;
            setRC2wait(0x3C);
            if (!_padClrIntSio0())
                return -3;
        }
    }

    selected = 0;
    other = (_padSioChan == 0);
    while (D_80087C4C >= 2) {
        s32 pending = _padFixResult[other];
        if (pending < 0)
            break;
        if (pending > 0) {
            selected = &_padInfoDir[other].subports[pending] - 1;
            D_80087BF4(selected);
        }
        switch (_padFixResult[other]) {
        case 4:
            _padFixResult[other] = 3;
            break;
        case 3:
            D_80087BF4(selected - 1);
            _padFixResult[other] = 1;
            break;
        case 0:
        case 1:
            selected = &_padInfoDir[other];
            D_80087BF4(selected);
            _padFuncClrCmdNo(selected);
            _padFixResult[other] = -1;
            break;
        }

        reply = _padSioRW(port, (u8)_padFuncGetTxd(port, multitap));
        if (reply < 0)
            return reply;
        setRC2wait(0x3C);
        if (!_padClrIntSio0())
            return -3;
        D_80087C4C--;
    }

    while (--D_80087C4C > 0) {
        reply = _padSioRW(port, (u8)_padFuncGetTxd(port, multitap));
        if (reply < 0)
            return reply;
        if (D_80087C50->baud != 0x22) {
            setRC2wait(0x3C);
            if (!_padClrIntSio0())
                return -3;
        }
    }

    _padWaitRXready();
    port->responseBuffer[port->responseIndex++] = D_80087C50->data;
    _padFuncNextPort(0);
    return 0;
}
