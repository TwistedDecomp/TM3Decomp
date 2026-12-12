#include "entity_storage.h"

void clearAllEntities(void) {
    clearEntityTileLists();
    destroyEntityList(&activeEntityList);
    destroyEntityList(&attachedEntityList);
}
