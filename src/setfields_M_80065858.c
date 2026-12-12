#include "pad_alignment.h"

void preparePadAlignment(PadPort *port) {
    u8 *alignment = port->alignment;
    port->command = 0x4D;
    port->commandSize = 6;
    port->commandData = alignment;
}
