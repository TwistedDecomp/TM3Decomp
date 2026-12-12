#include "gpu_packet_init.h"
#include "common.h"

void SetPolyG4(u8 *p) {
    p[3] = 0x8;
    p[7] = 0x38;
}
