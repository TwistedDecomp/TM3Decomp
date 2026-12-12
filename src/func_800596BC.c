#include "vblank.h"
#include "gpu_driver.h"
#include "interrupt_callbacks.h"
#include "gpu_environment.h"
#include "draw_sync.h"

typedef struct {
    GpuCommand command;
    s32 data, argument;
    u32 payload[21];
} GpuQueueEntry;

extern volatile GpuQueueEntry D_800D69D8[64];
extern volatile s32 D_80080F78, D_80080F7C;
extern volatile u32 *D_80080F64, *D_80080F58;
extern s32 D_80080F80;

#define DMA_BUSY (*D_80080F64 & 0x01000000)
#define GPU_READY (*D_80080F58 & 0x04000000)

void set_alarm(void);
s32 _exeque(void);
s32 get_alarm(void);
s32 SetIntrMask(s32 enabled);

s32 _addque2(GpuCommand command, s32 data, s32 size, s32 argument) {
    s32 i;

    set_alarm();
    while (((D_80080F78 + 1) & 63) == D_80080F7C) {
        if (get_alarm())
            return -1;
        _exeque();
    }

    D_80080F80 = SetIntrMask(0);
    GPU_QUEUE_CONTROL.callbackPending = 1;
    if (!GPU_QUEUE_CONTROL.queueMode ||
        (D_80080F78 == D_80080F7C && !DMA_BUSY &&
         !GPU_QUEUE_CONTROL.drawSyncCallback)) {
        while (!GPU_READY) {
        }
        command(data, argument);
        SetIntrMask(D_80080F80);
        return 0;
    }

    DMACallback(2, (InterruptHandler)_exeque);
    if (size) {
        for (i = 0; i < size / 4; i++)
            D_800D69D8[D_80080F78].payload[i] = ((u32 *)data)[i];
        D_800D69D8[D_80080F78].data = (s32)D_800D69D8[D_80080F78].payload;
    } else {
        D_800D69D8[D_80080F78].data = data;
    }
    D_800D69D8[D_80080F78].argument = argument;
    D_800D69D8[D_80080F78].command = command;
    D_80080F78 = (D_80080F78 + 1) & 63;
    SetIntrMask(D_80080F80);
    _exeque();
    return (D_80080F78 - D_80080F7C) & 63;
}
