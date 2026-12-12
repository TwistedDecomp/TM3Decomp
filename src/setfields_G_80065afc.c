#include "pad_alignment.h"

void preparePadCombinationQuery(PadPort *port, u8 byte) {
    setPadCommandByte(port, 0x47, byte);
}
