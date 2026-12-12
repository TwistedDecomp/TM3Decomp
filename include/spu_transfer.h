#ifndef TM3_SPU_TRANSFER_H
#define TM3_SPU_TRANSFER_H

#include "common.h"

enum {
    SPU_TRANSFER_ADDRESS = 0x1A6 / sizeof(u16),
    SPU_CONTROL = 0x1AA / sizeof(u16),
    SPU_TRANSFER_MODE = 0x30
};

extern volatile u16 *_spu_RXX;
extern volatile u32 *D_80087A74, *D_80087A78, *D_80087A7C;
extern s32 D_80087AC0;
/* The SDK tracks the requested mode separately from the effective mode. */
extern s32 _spu_trans_mode;
extern s32 _spu_transMode;
extern s32 _spu_EVdma;
extern s32 _spu_isCalled;

enum {
    SPU_PREPARE_READ, SPU_PREPARE_WRITE, SPU_SET_ADDRESS, SPU_START_DMA
};

extern u16 _spu_tsa;
extern u32 _spu_mem_mode_plus;

s32 _spu_t(s32 command, ...);
u32 _spu_Fw(u8 *data, u32 bytes);
s32 _spu_init(s32 warmStart);
void _spu_FsetRXX(s32 index, u32 address, s32 shiftAddress);
u32 _spu_FsetRXXa(s32 index, u32 address);
void writeSpuTransferFifo(const u16 *data, u32 bytes);
void selectSpuDmaWriteTiming(void);
void _spu_Fw1ts(void);
void selectSpuDmaReadTiming(void);
void _spu_Fr_(void *destination, u16 spuAddress, u32 blocks);

typedef struct {
    volatile s32 passes;
} SpuDelayCounter;

/* Retail waits on stack accesses after writing the sound registers. */
static inline void waitForSpuWrite(s32 iterations, u32 seed) {
    SpuDelayCounter counter;
    volatile u32 product;

    product = seed;
    counter = (SpuDelayCounter){0};
    while (counter.passes < iterations) {
        product *= 13;
        counter.passes += 1;
    }
}

#endif
