#include "player.h"

GpuRect completedSlice;
MovieDecode decode;
u32 *ringBuffer;
u32 *vlcBuffer0;
u32 *vlcBuffer1;
u16 *sliceBuffer0;
u16 *sliceBuffer1;
u32 endFrame;
DisplayEnv movieDisplay;
