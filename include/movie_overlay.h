#ifndef TM3_MOVIE_OVERLAY_H
#define TM3_MOVIE_OVERLAY_H

#include "common.h"

void relocateMovieOverlay(u8 *base, const u32 *relocations);
void loadAndPlayMovieOverlay(s32 movie, s32 allowSkip);

#endif
