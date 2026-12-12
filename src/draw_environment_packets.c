#include "gpu_environment.h"
#include "gpu_draw_area.h"
#include "gpu_draw_mode.h"

extern s16 D_80080E54, D_80080E56;
extern s32 get_ofs(s32 x, s32 y);
extern s32 get_tw(u8 *window);

typedef union {
    GpuRect clip;
    struct {
        u32 position, dimensions;
    } words;
} PacketRect;

static inline s16 clipDimension(s16 value, const s16 *limit) {
    s16 extent;

    if (value >= 0) {
        if (*limit - 1 < value) {
            extent = *limit - 1;
        } else {
            extent = value;
        }
    } else {
        extent = 0;
    }
    return extent;
}

static inline void buildDrawPacket(DrawPacket *packet, DrawEnvironment *env, s32 allowFill) {
    PacketRect rect;
    u32 *words = (u32 *)packet;
    int length = 1;

    words[length++] = get_cs(env->clip.x, env->clip.y);
    words[length++] = get_ce(env->clip.width + env->clip.x - 1,
                                    env->clip.y + env->clip.height - 1);
    words[length++] = get_ofs(env->xOffset, env->yOffset);
    words[length++] = get_mode(env->drawToDisplay, env->dither, env->texturePage);
    words[length++] = get_tw((u8 *)&env->textureWindow);
    words[length++] = 0xe6000000;
    if (env->clearBackground) {
        rect.clip.x = env->clip.x;
        rect.clip.y = env->clip.y;
        rect.clip.width = env->clip.width;
        rect.clip.height = env->clip.height;
        rect.clip.width = clipDimension(rect.clip.width, &D_80080E54);
        rect.clip.height = clipDimension(rect.clip.height, &D_80080E56);
        if (!allowFill || (rect.clip.x & 63) || (rect.clip.width & 63)) {
            rect.clip.x -= env->xOffset;
            rect.clip.y -= env->yOffset;
            words[length++] = 0x60000000 | (env->blue << 16) | (env->green << 8) | env->red;
            words[length++] = rect.words.position;
            words[length++] = rect.words.dimensions;
        } else {
            words[length++] = 0x02000000 | (env->blue << 16) | (env->green << 8) | env->red;
            words[length++] = rect.words.position;
            words[length++] = rect.words.dimensions;
        }
    }
    ((GpuTag *)words)->length = length - 1;
}

void SetDrawEnv(DrawPacket *packet, DrawEnvironment *env) {
    buildDrawPacket(packet, env, 0);
}

void SetDrawEnv2(DrawPacket *packet, DrawEnvironment *env) {
    buildDrawPacket(packet, env, 1);
}
