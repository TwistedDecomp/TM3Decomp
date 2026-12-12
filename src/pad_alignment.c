#include "pad_alignment.h"

s32 finishPadAlignment(PadPort *port) {
    s32 actuator;
    actuator = 0;
    if (port->actuatorCount) {
        do {
            u8 *mapping = port->alignment;
            s32 matches = 0;
            s32 slot;
            s32 requiredSlots;
            for (slot = 5; slot >= 0; slot--) {
                if (*mapping++ == actuator) {
                    matches++;
                }
            }
            requiredSlots = port->actuators[actuator].size;
            mapping = port->alignment;
            if (!requiredSlots) {
                requiredSlots = 1;
            }
            for (slot = 0; slot < 6; slot++) {
                if (*mapping++ == actuator) {
                    if (matches < requiredSlots) {
                        port->aligned[slot] = 0xFF;
                        matches--;
                    } else {
                        port->aligned[slot] = actuator;
                    }
                }
            }
        } while (++actuator < port->actuatorCount);
    }
    port->requestState = 0xFE;
    return 0;
}
