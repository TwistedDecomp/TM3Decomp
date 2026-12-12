#include "spu_transfer.h"
#include "spu_voice.h"

extern volatile u32 *D_80087A80;
extern s32 _spu_addrMode;
extern s32 _spu_mem_mode;
extern s32 _spu_mem_mode_unit;
extern s32 _spu_mem_mode_unitM;
extern s32 _spu_inTransfer;
extern volatile SpuTransferCallback _spu_IRQCallback;
extern const u16 D_80087AB0[];
extern const char D_800892B0[];
extern const char D_800892C0[];
extern volatile u16 _spu_RQ[];

extern s32 PsyqPrintf(const char *format, ...);

s32 _spu_init(s32 warmStart) {
    s32 i;
    u32 polls;

    *D_80087A80 |= 0xB0000;
    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    _spu_RXX[0xC0] = 0;
    _spu_RXX[0xC1] = 0;
    _spu_RXX[0xD5] = 0;
    _spu_Fw1ts();
    _spu_RXX[0xC0] = 0;
    _spu_RXX[0xC1] = 0;
    for (polls = 0; _spu_RXX[0xD7] & 0x7FF; polls++) {
        if (polls + 1 > 0xF00) {
            PsyqPrintf(D_800892B0, D_800892C0);
            break;
        }
    }

    _spu_mem_mode = 2;
    _spu_mem_mode_plus = 3;
    _spu_mem_mode_unit = 8;
    _spu_mem_mode_unitM = 7;
    _spu_RXX[0xD6] = 4;
    _spu_RXX[0xC2] = 0;
    _spu_RXX[0xC3] = 0;
    _spu_RXX[0xC6] = 0xFFFF;
    _spu_RXX[0xC7] = 0xFFFF;
    _spu_RXX[0xCC] = 0;
    _spu_RXX[0xCD] = 0;
    for (i = 0; i < 10; i++)
        _spu_RQ[i] = 0;

    if (warmStart == 0) {
        _spu_RXX[0xC8] = 0;
        _spu_RXX[0xC9] = 0;
        _spu_RXX[0xCA] = 0;
        _spu_RXX[0xCB] = 0;
        _spu_RXX[0xD8] = 0;
        _spu_RXX[0xD9] = 0;
        _spu_RXX[0xDA] = 0;
        _spu_RXX[0xDB] = 0;
        _spu_tsa = 0x200;
        writeSpuTransferFifo(D_80087AB0, 0x10);
        for (i = 0; i < 24; i++) {
            _spu_RXX[i * 8 + 0] = 0;
            _spu_RXX[i * 8 + 1] = 0;
            _spu_RXX[i * 8 + 2] = 0x3FFF;
            _spu_RXX[i * 8 + 3] = 0x200;
            _spu_RXX[i * 8 + 4] = 0;
            _spu_RXX[i * 8 + 5] = 0;
        }
        _spu_RXX[0xC4] = 0xFFFF;
        _spu_RXX[0xC5] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_RXX[0xC6] = 0xFFFF;
        _spu_RXX[0xC7] = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
    }

    _spu_inTransfer = 1;
    _spu_RXX[0xD5] = 0xC000;
    _spu_transferCallback = 0;
    _spu_IRQCallback = 0;
    return 0;
}
