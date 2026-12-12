#include "pad_alignment.h"

void _padSetAct(PadPort *port, u8 *data, s32 size) {
    port->actuatorData = data;
    port->actuatorDataSize = size;
}
