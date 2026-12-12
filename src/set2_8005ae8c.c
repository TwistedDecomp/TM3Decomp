#include "gpu_packet_init.h"
#include "common.h"

void SetSemiTrans(void *packet, s32 b) {
    u8 *p = packet;
    p[7] = b ? (p[7] | 2) : (p[7] & 0xFD);
}
