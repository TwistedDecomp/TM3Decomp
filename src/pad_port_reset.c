#include "pad_alignment.h"

void resetPadPortState(PadPort *port) {
    u8 *slot;
    s32 i;
    s32 unmapped;

    if (port->state != 0) {
        slot = port->aligned;
        unmapped = 0xFF;
        i = sizeof(port->aligned) - 1;
        port->state = 0;
        port->requestState = 0;
        port->modeId = 0;
        port->prepare = 0;
        port->finish = 0;
        port->modeCount = 0;
        port->currentMode = 0;
        port->modeId = 0;
        port->actuatorCount = 0;
        port->combinationCount = 0;
        port->modes = 0;
        port->actuators = 0;
        port->combinations = 0;
        port->command = 0;
        port->response38 = 0;
        port->response39 = 0;
        do {
            *slot = unmapped;
            i -= 1;
            slot++;
        } while (i >= 0);
    }
}
