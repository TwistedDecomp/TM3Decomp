#include "entity_storage.h"

void requestEntityRemoval(void *payload) {
    if (isEntityPayloadRegistered(payload)) {
        entityHeaderFromPayload(payload)->pendingRemoval = 1;
    }
}
