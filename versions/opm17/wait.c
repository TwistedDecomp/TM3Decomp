#include "vblank.h"

void waitDemoDisplay(s32 duration) {
    s32 frame;
    for (frame = 0; frame < duration * 30; ++frame)
        VSync(0);
}
