#include "pad_alignment.h"

s32 PadSetMainMode(s32 socket, s32 mode, s32 lock) {
    PadPort *port = _padFuncPort2Info(socket);
    return _padSetMainMode(port, mode, lock);
}
