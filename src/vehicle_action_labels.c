#include "common.h"

#define LABEL __attribute__((section(".sdata.actions"), aligned(4)))

char freezeActionLabel[] LABEL = "FREEZE";
char jumpActionLabel[] LABEL = "JUMP";
