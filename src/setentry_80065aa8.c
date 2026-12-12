#include "pad_alignment.h"

void preparePadModelQuery(PadPort *port) {
    port->command = 0x45;
    port->commandData = 0;
    port->commandSize = 0;
}
