#ifndef TM3_GPU_ENVIRONMENT_H
#define TM3_GPU_ENVIRONMENT_H

#include "gpu_tag.h"
#include "gpu_image.h"

typedef struct {
    GpuRect display, screen;
    u8 isinter, isrgb24, pad0, pad1;
} DisplayEnv;

DisplayEnv *PutDispEnv(DisplayEnv *display);
DisplayEnv *GetDispEnv(DisplayEnv *display);
DisplayEnv *SetDefDispEnv(DisplayEnv *env, s32 x, s32 y, s32 width, s32 height);

typedef struct {
    GpuTag tag;
    u32 commands[15];
} DrawPacket;
typedef struct {
    GpuRect clip;
    s16 xOffset, yOffset;
    GpuRect textureWindow;
    u16 texturePage;
    u8 dither, drawToDisplay, clearBackground, red, green, blue;
    DrawPacket packet;
} DrawEnvironment;

typedef struct {
    u8 debugLevel, reverse;
    s16 vramWidth, vramHeight;
    u8 reserved08[8];
    u8 currentEnvironment[sizeof(DrawEnvironment)];
} GraphicsDisplayState;

typedef struct {
    u8 type, queueMode, debugLevel, reverse;
    s16 vramWidth, vramHeight;
    volatile s32 callbackPending;
    void (*drawSyncCallback)(void);
    u8 currentEnvironment[sizeof(DrawEnvironment)];
} GpuQueueControl;
extern GpuQueueControl D_80080E50;

#define GPU_QUEUE_CONTROL D_80080E50

DrawEnvironment *SetDefDrawEnv(DrawEnvironment *env, s32 x, s32 y, s32 width, s32 height);
s32 SetVideoMode(s32 mode);
s32 GetVideoMode(void);
s32 SetGraphDebug(s32 level);
s32 SetGraphQueue(s32 mode);
void SetDispMask(s32 mask);
void SetDrawEnv(DrawPacket *packet, DrawEnvironment *env);
void SetDrawEnv2(DrawPacket *packet, DrawEnvironment *env);
DrawEnvironment *PutDrawEnv(DrawEnvironment *env);
void DrawOTag(u32 *ot);
void DrawOTagEnv(u32 *ot, DrawEnvironment *env);

#endif
