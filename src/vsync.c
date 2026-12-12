#include "vblank.h"

/* LIBETC VSync. These pointers address GPU status and root counter 1. */
extern volatile s32 *D_80086868;
extern volatile s32 *D_8008686C;
extern s32 D_80086874;

extern void waitForTargetVBlank(s32 a, s32 b);

s32 VSync(s32 mode) {
    s32 gpuStatus;
    s32 elapsed;
    s32 timeoutUnits;
    s32 targetVBlank;
    volatile s32 timerSample;

    gpuStatus = *D_80086868;

    do {
        timerSample = *D_8008686C;
    } while (timerSample != *D_8008686C);

    elapsed = ((u32)timerSample - Hcount) & 0xFFFF;

    if (mode < 0) {
        return Vcount;
    }
    if (mode == 1) {
        return elapsed;
    }

    if (mode > 0) {
        targetVBlank = D_80086874 + (mode - 1);
    } else {
        targetVBlank = D_80086874;
    }

    timeoutUnits = 0;
    if (mode > 0) {
        timeoutUnits = mode - 1;
    }

    waitForTargetVBlank(targetVBlank, timeoutUnits);

    gpuStatus = *D_80086868;
    waitForTargetVBlank((u32)Vcount + 1, 1);

    if ((gpuStatus & 0x400000) && ((gpuStatus ^ *D_80086868) >= 0)) {
        do {
        } while (!((gpuStatus ^ *D_80086868) & 0x80000000));
    }

    D_80086874 = Vcount;

    do {
        Hcount = *D_8008686C;
    } while (Hcount != *D_8008686C);

    return elapsed;
}
