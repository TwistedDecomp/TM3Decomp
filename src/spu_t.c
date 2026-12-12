#include "common.h"

enum {
    SPU_TRANSFER_ADDRESS = 0x1A6 / sizeof(u16),
    SPU_CONTROL = 0x1AA / sizeof(u16),
    SPU_TRANSFER_MODE = 0x30
};

enum {
    SPU_PREPARE_READ, SPU_PREPARE_WRITE, SPU_SET_ADDRESS, SPU_START_DMA
};

extern volatile u16 *_spu_RXX;
extern volatile u32 *D_80087A74, *D_80087A78, *D_80087A7C;
extern s32 D_80087AC0;
extern u16 _spu_tsa;
extern u32 _spu_mem_mode_plus;
extern u32 D_80087AC4, D_80087AC8;

void selectSpuDmaWriteTiming(void);
void selectSpuDmaReadTiming(void);

typedef void *va_list;
#define va_start(ap, last) ((ap) = (char *)(&(last) + 1))
#define va_arg(ap, type) (((ap) = ((char *)(ap)) += sizeof(type)), *(type *)((char *)(ap) - sizeof(type)))

s32 _spu_t(s32 mode, ...) {
    va_list arguments;
    u32 polls;
    u32 count;
    u32 dma;
    u16 expected;
    u16 control;

    va_start(arguments, mode);

    switch (mode) {
    case SPU_SET_ADDRESS:
        count = va_arg(arguments, u32);
        _spu_RXX[SPU_TRANSFER_ADDRESS] =
            _spu_tsa = count >> _spu_mem_mode_plus;
        break;
    case SPU_PREPARE_WRITE:
        D_80087AC0 = 0;
        polls = 0;
        while (_spu_RXX[SPU_TRANSFER_ADDRESS] != _spu_tsa) {
            if (++polls > 0xF00)
                return -2;
        }
        control = _spu_RXX[SPU_CONTROL];
        control &= ~SPU_TRANSFER_MODE;
        control |= 0x20;
        _spu_RXX[SPU_CONTROL] = control;
        break;
    case SPU_PREPARE_READ:
        D_80087AC0 = 1;
        polls = 0;
        while (_spu_RXX[SPU_TRANSFER_ADDRESS] != _spu_tsa) {
            if (++polls > 0xF00)
                return -2;
        }
        control = _spu_RXX[SPU_CONTROL];
        control &= ~SPU_TRANSFER_MODE;
        control |= 0x30;
        _spu_RXX[SPU_CONTROL] = control;
        break;
    case SPU_START_DMA:
        expected = D_80087AC0 == 1 ? 0x30 : 0x20;
        polls = 0;
        while ((_spu_RXX[SPU_CONTROL] & SPU_TRANSFER_MODE) != expected) {
            if (++polls > 0xF00)
                return -2;
        }
        if (D_80087AC0 == 1)
            selectSpuDmaReadTiming();
        else
            selectSpuDmaWriteTiming();
        count = va_arg(arguments, u32);
        D_80087AC4 = count;
        count = va_arg(arguments, u32);
        D_80087AC8 = count / 64;
        D_80087AC8 += (count % 64) ? 1 : 0;
        *D_80087A74 = D_80087AC4;
        *D_80087A78 = (D_80087AC8 << 16) | 16;
        if (D_80087AC0 == 1)
            dma = 0x01000200;
        else
            dma = 0x01000201;
        *D_80087A7C = dma;
        break;
    }
    return 0;
}
