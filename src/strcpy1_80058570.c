#include "gpu_environment.h"

extern DisplayEnv D_80080EBC;
extern u8 *PsyqMemcpy(u8 *dst, u8 *src, s32 len);

DisplayEnv *GetDispEnv(DisplayEnv *display) {
    PsyqMemcpy((u8 *)display, (u8 *)&D_80080EBC, sizeof(*display));
    return display;
}
