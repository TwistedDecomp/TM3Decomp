#include "pad_alignment.h"

void preparePadCommand4B(PadPort *port) {
    port->command = 0x4B;
    port->commandData = 0;
    port->commandSize = 0;
}
