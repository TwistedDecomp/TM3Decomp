#include "pad_alignment.h"

s32 mtapChkEngCmd(PadPort *port) {
    PadPort *subport;
    s32 i;
    s32 active;

    if (port->modeId == 0) {
        return 1;
    }
    if (port->subports != 0) {
        if (port->requestState != 0xFF) {
            return 1;
        }
        i = 0;
        subport = port->parent->subports;
        do {
            s32 state = subport->requestState;
            if (state != 0xFF) {
                if (state != 0) {
                    return 1;
                }
            }
            i++;
            subport++;
        } while (i < 4);
        return 0;
    }

    active = 0;
    if (port->parent->requestState != 0xFF || port->requestState != 0xFF) {
        active = 1;
    }
    return active;
}
