#include "input_slot.h"

extern void PadInitMtap(u8 *a, u8 *b);
extern void PadStartCom(void);

void initializeControllerPorts(void) {
    PadInitMtap((u8 *)&controllerPortPackets[0], (u8 *)&controllerPortPackets[1]);
    PadStartCom();
    resetControllerInputSlots();
}
