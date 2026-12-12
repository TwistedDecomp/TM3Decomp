#include "pad_alignment.h"

s32 _padGetActSize(PadPort *port) {
    s32 modeBytes = padModeBytes(port);
    s32 actuatorBytes = padActuatorBytes(port) + 4;
    return modeBytes + actuatorBytes + port->combinationStorageBytes;
}
