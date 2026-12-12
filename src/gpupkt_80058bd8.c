#include "gpu_draw_mode.h"

u32 get_mode(s32 drawToDisplay, s32 dither, s32 texturePage) {
    return drawModeCommand(drawToDisplay, dither, texturePage);
}
