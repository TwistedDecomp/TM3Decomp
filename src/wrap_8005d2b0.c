#include "disc_callback.h"

extern s32 CD_sync(s32 mode, u8 *result);

s32 CdSync(s32 mode, u8 *result) {
    return CD_sync(mode, result);
}
