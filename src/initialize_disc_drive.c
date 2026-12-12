#include "disc_file.h"
#include "vblank.h"
#include "disc_callback.h"

void initializeDiscDrive(void) {
    s32 i;
    CdInit();
    for (i = 0; i < 4; i++) {
        VSync(0);
    }
    CdSync(0, 0);
    for (i = 0; i < 4; i++) {
        VSync(0);
    }
}
