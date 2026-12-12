#include "entity_storage.h"
#include "tile_map.h"

static inline MapTile *tileAtCell(s32 column, s32 row) {
    TileMap *map = activeTileMap;
    u32 index = map->grid[row][column];

    if (index != 0xFFFF)
        return &map->tiles[index];
    return 0;
}

MapTile *findEntityMapTile(EntityHeader *entity) {
    s16 x = entity->position[0], z = entity->position[2];
    s32 column = (x >> 10) + 32;
    s32 row = (z >> 10) + 32;

    if ((u32)column >= 64 || row < 0 || row >= 64)
        return 0;
    return tileAtCell(column, row);
}
