#ifndef TM3_GPU_PACKET_INIT_H
#define TM3_GPU_PACKET_INIT_H

#include "common.h"

void SetLineG2(u8 *packet);
void SetPolyF3(u8 *packet);
void SetPolyF4(u8 *packet);
void SetPolyFT4(u8 *packet);
void SetPolyG4(u8 *packet);
void SetPolyGT4(u8 *packet);
void SetSprt(u8 *packet);
void SetTile(u8 *packet);
void SetSemiTrans(void *packet, s32 enabled);
void SetShadeTex(void *packet, s32 enabled);

#endif
