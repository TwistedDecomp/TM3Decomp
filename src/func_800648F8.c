#include "pad_alignment.h"

extern s32 _padSioState;
extern s32 (*D_80087C58[5])(PadPort *);
extern void (*_padFuncNextPort)(s32);
extern void setRC2wait(s32 duration);
extern s32 _padClrIntSio0(void);

void stepPadSerialTransfer(PadPort *port) {
    s32 state;
    s32 result;

    result = D_80087C58[_padSioState++](port);
    if (result >= 0) {
        state = _padSioState;
        if (state && (state != 3 || port->responseBuffer[0] != 0x80)) {
            setRC2wait(60);
            if (!_padClrIntSio0())
                _padFuncNextPort(-3);
        }
        if (_padSioState >= 5)
            _padSioState--;
    } else {
        _padFuncNextPort(result);
    }
}
