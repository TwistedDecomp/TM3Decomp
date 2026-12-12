#include "draw_sync.h"
#include "gpu_driver.h"
#include "gpu_environment.h"

extern const char D_80088B78[];

s32 DrawSync(s32 mode) {
    if (D_80080E50.debugLevel >= 2) {
        D_80080E4C(D_80088B78, mode);
    }
    return D_80080E48->sync(mode);
}
