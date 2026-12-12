#include "tile_map.h"

/* PsyQ common reference to the initialized map pointer in tile_map.c. */
TileMap *activeTileMap;

s32 sampleMapShade(s32 x, s32 z) {
    s32 column = (x >> 10) + 32;
    TileMap *map;
    s32 row = (z >> 10) + 32;

    if ((u32)column < 64 && row >= 0 && row < 64) {
        u32 index;
        map = activeTileMap;
        index = map->grid[row][column];
        if (index != 0xFFFF) {
            u32 subrow = ((u32)z >> 8) & 3;
            MapTile *tile;

            /* Four shade values occupy one 16-bit row. */
            column = (u32)x >> 6;
            column &= 12;
            tile = &map->tiles[index];
            return ((u32)tile->rows[subrow] & (15u << column)) >> column;
        }
    }
    return 0;
}
