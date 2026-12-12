#include "gpu_environment.h"

DrawEnvironment *SetDefDrawEnv(DrawEnvironment *env, s32 x, s32 y, s32 width, s32 height) {
    s32 videoMode = GetVideoMode();

    env->clip.x = x;
    env->clip.y = y;
    env->clip.width = width;
    env->textureWindow.x = 0;
    env->textureWindow.y = 0;
    env->textureWindow.width = 0;
    env->textureWindow.height = 0;
    env->red = 0;
    env->green = 0;
    env->blue = 0;
    env->dither = 1;
    env->clip.height = height;
    if (videoMode != 0) {
        env->drawToDisplay = height <= 288;
    } else {
        env->drawToDisplay = height <= 256;
    }
    env->xOffset = x;
    env->yOffset = y;
    env->texturePage = 10;
    env->clearBackground = 0;
    return env;
}
