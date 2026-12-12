#include "pad_alignment.h"

s32 _padSetActAlign(PadPort *port, u8 *alignment) {
    if (_padFuncChkEng(port)) {
        return 0;
    }
    port->requestState = 1;
    port->prepare = preparePadAlignment;
    port->alignment = alignment;
    port->finish = finishPadAlignment;
    return 1;
}
