#include "vblank.h"
#include "interrupt_callbacks.h"

extern u8 D_80080E52;
extern char D_80088C1C[];
extern void (*D_80080E4C)();
extern s32 *D_80080F64;
extern s32 *D_80080F58;
extern s32 D_80080F8C[];
extern s32 D_80080F90[];
extern s32 *D_80080E48;
extern s32 get_alarm(void);
extern void GPU_dummy(void);

s32 DrawOTag2(void *arg0) {
    if (D_80080E52 >= 2) {
        D_80080E4C(D_80088C1C, arg0);
    }
    D_80080F8C[0] = VSync(-1) + 0xF0;
    D_80080F90[0] = 0;
    while ((*(volatile s32 *)D_80080F64 & 0x1000000) ||
           !(*(volatile s32 *)D_80080F58 & 0x4000000)) {
        if (get_alarm() != 0) {
            goto fail;
        }
    }
    DMACallback(2, GPU_dummy);
    ((void (*)(void *))D_80080E48[6])(arg0);
    return 0;
fail:
    return -1;
}
