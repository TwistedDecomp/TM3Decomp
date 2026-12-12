#include "pad_alignment.h"

void preparePadActuatorQuery(PadPort *port, u8 byte) {
    setPadCommandByte(port, 0x46, byte);
}
