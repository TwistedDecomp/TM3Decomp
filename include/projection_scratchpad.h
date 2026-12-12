#ifndef TM3_PROJECTION_SCRATCHPAD_H
#define TM3_PROJECTION_SCRATCHPAD_H

#include "common.h"

/* RTPT transforms three vertices. The draw loops advance their output cursor
 * by one batch before storing packed screen coordinates and optional depths. */
enum { RTPT_VERTEX_COUNT = 3 };
#define MODEL_SCREEN_XY ((s32 *)0x1F800000)
#define MODEL_SCREEN_DEPTH ((s32 *)0x1F800200)
/* Vehicle rendering uses the lower scratchpad for part matrices. */
#define VEHICLE_SCREEN_XY ((s32 *)0x1F8000E0)

#endif
