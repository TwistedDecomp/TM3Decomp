#include "disc_callback.h"

extern s32 CD_ready(s32 mode, u8 *result);

s32 CdReady(s32 mode, u8 *result) {
    return CD_ready(mode, result);
}
