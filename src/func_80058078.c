#include "gpu_environment.h"
#include "gpu_driver.h"

typedef struct {
    u16 start;
    u16 end;
} HorizontalRange;

typedef struct {
    GraphicsDisplayState state;
    DisplayEnv display;
} GraphicsEnvironmentState;

extern GraphicsEnvironmentState D_80080E52;
extern DisplayEnv D_80080EBC;
extern HorizontalRange D_80080F24[2][5];
extern u8 D_80080F4C[5];
extern const char D_80088C64[];
extern u8 *PsyqMemcpy(u8 *dst, u8 *src, s32 length);

#define CLAMP(value, low, high) \
    ((value) < (low) ? (low) : ((value) > (high) ? (high) : (value)))
#define RECT_EQ(left, right)                                                   \
    (((volatile GpuRect *)(left))->x == (right).x &&                           \
     ((volatile GpuRect *)(left))->y == (right).y &&                           \
     ((volatile GpuRect *)(left))->width == (right).width &&                   \
     ((volatile GpuRect *)(left))->height == (right).height)

DisplayEnv *PutDispEnv(DisplayEnv *envIn) {
    DisplayEnv *env = envIn;
    s32 hStart;
    s32 hEnd;
    s32 vStart;
    s32 vEnd;
    s32 mode;
    s32 horizontalMode;
    s32 rangeWidth;

    mode = 0x08000000;
    if (D_80080E52.state.debugLevel >= 2) {
        D_80080E4C(D_80088C64, env);
    }

    D_80080E48->writeControl(
        ((env->display.y & 0x3FF) << 10) | 0x05000000 |
        (env->display.x & 0x3FF));

    if (*(u32 *)&D_80080E52.display.isinter != *(u32 *)&env->isinter ||
        !RECT_EQ(&D_80080E52.display.display, env->display)) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) {
            mode |= 8;
        }
        if (env->isrgb24) {
            mode |= 0x10;
        }
        if (env->isinter) {
            mode |= 0x20;
        }
        if (D_80080E52.state.reverse) {
            mode |= 0x80;
        }
        if (env->display.width <= 280) {
        } else if (env->display.width <= 352) {
            mode |= 1;
        } else if (env->display.width <= 400) {
            mode |= 0x40;
        } else if (env->display.width <= 560) {
            mode |= 2;
        } else {
            mode |= 3;
        }
        if (env->display.height <= (!env->pad0 ? 256 : 288)) {
        } else {
            mode |= 0x24;
        }
        D_80080E48->writeControl(mode);
        env->pad0 = 8;
    }

    if (!RECT_EQ(&D_80080EBC.screen, env->screen) || env->pad0 == 8) {
        env->pad0 = GetVideoMode();
        vStart = env->screen.y + (env->pad0 ? 19 : 16);
        vEnd = vStart + (env->screen.height ? env->screen.height : 240);

        if (env->display.width <= 280) {
            horizontalMode = 0;
        } else if (env->display.width <= 352) {
            horizontalMode = 1;
        } else if (env->display.width <= 400) {
            horizontalMode = 2;
        } else if (env->display.width <= 560) {
            horizontalMode = 3;
        } else {
            horizontalMode = 4;
        }

        hStart = D_80080F24[env->pad0][horizontalMode].start +
                 env->screen.x * D_80080F4C[horizontalMode];
        rangeWidth = D_80080F24[env->pad0][horizontalMode].end -
                     D_80080F24[env->pad0][horizontalMode].start;
        hEnd = hStart +
               (env->screen.width ? (rangeWidth * env->screen.width) >> 8
                                  : rangeWidth);

        if (env->pad0) {
            hStart = CLAMP(hStart, 540, 3220);
            hEnd = CLAMP(hEnd, hStart + D_80080F4C[horizontalMode] * 4,
                         3260);
            vStart = CLAMP(vStart, 19, 303);
            vEnd = CLAMP(vEnd, vStart + 2, 305);
        } else {
            hStart = CLAMP(hStart, 500, 3250);
            hEnd = CLAMP(hEnd, hStart + D_80080F4C[horizontalMode] * 4,
                         3290);
            vStart = CLAMP(vStart, 16, 257);
            vEnd = CLAMP(vEnd, vStart + 2, 258);
        }

        D_80080E48->writeControl(
            ((hEnd & 0xFFF) << 12) | 0x06000000 | (hStart & 0xFFF));
        D_80080E48->writeControl(
            ((vEnd & 0x3FF) << 10) | 0x07000000 | (vStart & 0x3FF));
    }

    PsyqMemcpy((u8 *)&D_80080EBC, (u8 *)env, sizeof(*env));
    return env;
}
