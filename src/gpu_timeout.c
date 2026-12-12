#include "gpu_queue.h"

extern s32 PsyqPrintf(const char *format, ...);
extern volatile u32 *D_80080F5C, *D_80080F74;
extern s32 D_80080F88;
extern const char D_80088C7C[];

s32 get_alarm(void) {
    if (D_80080F8C[0] < VSync(-1) || D_80080F90[0]++ > 0xF0000) {
        /* LIBGPU reads GPU status once before collecting the diagnostic values. */
        (void)*D_80080F58;
        PsyqPrintf(D_80088C7C, (D_80080F78 - D_80080F7C) & 0x3F,
                      *D_80080F58, *D_80080F64, *D_80080F5C);
        D_80080F88 = SetIntrMask(0);
        D_80080F7C = 0;
        D_80080F78 = D_80080F7C;
        *D_80080F64 = 0x401;
        *D_80080F74 |= 0x800;
        *D_80080F58 = 0x02000000;
        *D_80080F58 = 0x01000000;
        SetIntrMask(D_80080F88);
        return -1;
    }
    return 0;
}
