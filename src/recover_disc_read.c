#include "disc_file.h"
#include "vblank.h"
#include "disc_callback.h"

void recoverDiscRead(void) {
    s32 i;
    CdInit();
    CdSync(0, 0);
    for (i = 0; i < 20; i++) {
        VSync(0);
    }
    CdSync(0, 0);
}
