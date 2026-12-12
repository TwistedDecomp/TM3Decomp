#include "gpu_driver.h"
#include "gpu_environment.h"

extern const char D_80088C1C[];

void DrawOTag(u32 *ot) {
    GraphicsDriver *driver;
    if (D_80080E50.debugLevel >= 2) {
        D_80080E4C(D_80088C1C, (u32)ot);
    }
    driver = D_80080E48;
    driver->enqueue(driver->submit.command, (s32)ot, 0, 0);
}
