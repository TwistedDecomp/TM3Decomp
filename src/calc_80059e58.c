#include "vblank.h"
#include "common.h"

extern s32 D_80080F8C[];
extern s32 D_80080F90[];

void set_alarm(void) {
    D_80080F8C[0] = VSync(-1) + 0xF0;
    D_80080F90[0] = 0;
}
