#include "pad_alignment.h"

s32 PadSetActAlign(s32 socket, u8 *alignment) {
    PadPort *port = _padFuncPort2Info(socket);
    return _padSetActAlign(port, alignment);
}
