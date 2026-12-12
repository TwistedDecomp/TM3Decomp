#include "gpu_environment.h"
#include "gpu_driver.h"

extern const char D_80088B08[];
extern GraphicsDisplayState D_80080E52;

s32 SetGraphDebug(s32 level) {
    GraphicsDisplayState *display = &D_80080E52;
    s32 previous = display->debugLevel;

    if ((display->debugLevel = level) != 0) {
        D_80080E4C(D_80088B08, display->debugLevel,
                   ((u8 *)display)[-2], display->reverse);
    }
    return previous;
}
