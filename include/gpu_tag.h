#ifndef TM3_GPU_TAG_H
#define TM3_GPU_TAG_H

#include "common.h"

typedef struct {
    u32 address : 24;
    u32 length : 8;
} GpuTag;

typedef union {
    u32 word;
    u8 rgb[3];
    struct { u8 red, green, blue, code; } bytes;
} GpuColorCommand;

typedef struct {
    GpuTag tag;
    u8 red0, green0, blue0, code;
    s32 screen0;
    u8 red1, green1, blue1, pad;
    s32 screen1;
} GouraudLine;

#define setaddr(packet, _addr) (((GpuTag *)(packet))->address = (u32)(_addr))
#define getaddr(packet) ((u32)(((GpuTag *)(packet))->address))
#define addPrim(orderingTable, packet) \
    setaddr(packet, getaddr(orderingTable)), setaddr(orderingTable, packet)

/* Project spelling for the stock LIBGPU addPrim macro. */
#define gpuLinkPacket(head, packet) addPrim(head, packet)

#endif
