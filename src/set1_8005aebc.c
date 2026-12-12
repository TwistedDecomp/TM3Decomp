#include "gpu_packet_init.h"
#include "common.h"

void SetShadeTex(void *packet, s32 b) {
    u8 *p = packet;
    p[7] = b ? (p[7] | 1) : (p[7] & 0xFE);
}
