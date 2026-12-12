#include "entity_storage.h"
#include "tile_map.h"

s32 isEntityOutsideMapTiles(struct Entity *entity) {
    return !findEntityMapTile(entityHeaderFromPayload(entity));
}
