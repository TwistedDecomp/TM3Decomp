#include "pad_alignment.h"

void _padCmdParaMode(PadPort *port, u8 byte) {
    setPadCommandByte(port, 0x43, byte);
}
