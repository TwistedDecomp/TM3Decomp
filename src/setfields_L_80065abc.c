#include "pad_alignment.h"

void preparePadModeQuery(PadPort *port, u8 byte) {
    setPadCommandByte(port, 0x4C, byte);
}
