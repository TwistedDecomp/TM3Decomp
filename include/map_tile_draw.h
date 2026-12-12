#ifndef TM3_MAP_TILE_DRAW_H
#define TM3_MAP_TILE_DRAW_H

#include "tile_map.h"

#include "player_view.h"

s32 drawVisibleTerrainTiles(u32 *table, u8 *cursor, s32 buckets, u8 *limit,
                  s32 remaining, PlayerView *view);

#endif
