#include "common.h"

s32 passwordButtonCount __attribute__((section(".sdata"))) = 0;
s32 passwordAwaitingConfirm __attribute__((section(".sdata"))) = 0;
const char menuIntegerFormat[] __attribute__((section(".sdata.menuFormat"))) = "%d";
