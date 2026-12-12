#include "pad_bios.h"

extern void DisablePAD(void);
extern void StopPAD2(void);

void StopPAD(void) {
    DisablePAD();
    StopPAD2();
    RemovePatchPad();
    init_pad_flag = 0;
}
