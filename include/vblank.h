#ifndef TM3_VBLANK_H
#define TM3_VBLANK_H

#include "common.h"

extern volatile s32 Hcount, Vcount;
s32 VSync(s32 mode);

#endif
