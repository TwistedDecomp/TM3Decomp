#include "spu_transfer.h"

void SpuSetCommonMasterVolume(s16 left, s16 right) {
    u16 *registers = (u16 *)_spu_RXX;
    registers[0x180 / 2] = left & 0x7FFF;
    registers[0x182 / 2] = right & 0x7FFF;
}
