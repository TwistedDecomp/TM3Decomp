#include "gpu_packet_init.h"
#include "common.h"

void SetPolyF4(u8 *p) {
    p[3] = 0x5;
    p[7] = 0x28;
}
