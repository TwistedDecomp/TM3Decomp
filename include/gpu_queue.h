#ifndef TM3_GPU_QUEUE_H
#define TM3_GPU_QUEUE_H

#include "vblank.h"
#include "gpu_queue_storage.h"

extern volatile s32 D_80080F78, D_80080F7C;
extern volatile u32 *D_80080F64, *D_80080F58;

#define DMA_BUSY (*D_80080F64 & 0x01000000)
#define GPU_READY (*D_80080F58 & 0x04000000)

void set_alarm(void);
s32 _exeque(void);
s32 get_alarm(void);
s32 SetIntrMask(s32 enabled);

extern s32 D_80080F8C[], D_80080F90[];
void GPU_dummy(void);

#endif
