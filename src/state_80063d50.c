#include "pad_alignment.h"

s32 PadGetState(s32 socket) {
    PadPort *port = _padFuncPort2Info(socket);
    if (port->command == 0 && port->response38 == 0) {
        if (port == port->parent || port->response39 == 0) {
            if (*port->readBuffer == 0) {
                return port->state;
            }
        }
    }
    switch (port->state) {
    case 3: return 1;
    case 2: return 1;
    case 6: return 4;
    default: return port->state;
    }
}
