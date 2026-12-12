#include "tile_map.h"
#include "entity_storage.h"

MapTile *activeCollisionCells = 0;

void clearEntityTileLists(void) {
    MapTile *cell = activeCollisionCells;

    while (cell != 0) {
        MapTile *next = cell->nextCollisionCell;
        cell->drawHead = 0;
        cell->collisionHead = 0;
        cell->nextCollisionCell = 0;
        cell = next;
    }
    activeCollisionCells = 0;
}

void registerEntityInTile(EntityHeader *item) {
    MapTile *cell = findEntityMapTile(item);

    if (cell == 0) {
        return;
    }
    if (cell->drawHead == 0 && cell->collisionHead == 0) {
        MapTile *previous = activeCollisionCells;
        activeCollisionCells = cell;
        cell->nextCollisionCell = previous;
    }
    if (item->draw != 0) {
        item->drawNext = cell->drawHead;
        cell->drawHead = item;
    }
    if (item->hasCollisionHandler != 0) {
        item->collisionNext = cell->collisionHead;
        cell->collisionHead = item;
    }
}
