#include "entity_storage.h"

void prependEntityHeader(EntityHeader *node, EntityHeader **list) {
    EntityHeader *cur;
    node->previous = 0;
    cur = *list;
    node->next = cur;
    if (cur != 0) {
        cur->previous = node;
    }
    *list = node;
}
