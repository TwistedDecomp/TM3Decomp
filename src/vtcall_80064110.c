#include "pad_alignment.h"

void PadSetAct(s32 socket, u8 *data, s32 size) {
    PadPort *port = _padFuncPort2Info(socket);
    _padSetAct(port, data, size);
}
