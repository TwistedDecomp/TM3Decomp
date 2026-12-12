#include "pad_alignment.h"

void _padSetCmd(PadPort *port, u8 command, u8 *data, u8 size) {
    port->command = command;
    port->commandData = data;
    port->commandSize = size;
}
