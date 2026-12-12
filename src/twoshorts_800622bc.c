#include "spu_transfer.h"

void SpuSetCommonCDVolume(s16 left, s16 right) {
    u16 *registers = (u16 *)_spu_RXX;
    registers[0x1B0 / 2] = left;
    registers[0x1B2 / 2] = right;
}
