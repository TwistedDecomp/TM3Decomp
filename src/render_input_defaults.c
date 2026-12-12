#include "common.h"

#define INPUT_STATE __attribute__((section(".sdata.inputstate"), aligned(4)))
#define BACKGROUND __attribute__((section(".sdata.background"), aligned(4)))

s8 pausedControllerPorts[4] INPUT_STATE = { 0, 1, 2, 3 };
u8 textureAnimationFrames[8] INPUT_STATE = { 0 };

/* Three record counts, reserved byte, clear RGB and reserved byte. */
u8 emptyBackgroundHeader[8] BACKGROUND = { 0, 0, 0, 0, 1, 1, 1, 0 };
u8 rumbleActuatorChannels[6] BACKGROUND = { 0, 1, 0xFF, 0xFF, 0xFF, 0xFF };
s32 drawingPlayerIndex __attribute__((section(".sdata.drawingplayer"), aligned(4))) = 0;
