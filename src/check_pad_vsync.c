#include "common.h"

extern s32 _padChkVsync(void);

s32 CheckPadVSync(void) {
    return _padChkVsync();
}
