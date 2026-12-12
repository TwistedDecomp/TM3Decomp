#include "entity_storage.h"

void unlinkEntityHeader(EntityHeader *node, EntityHeader **head) {
    if (node->previous != 0) {
        node->previous->next = node->next;
    }
    if (node->next != 0) {
        node->next->previous = node->previous;
    }
    if (*head == node) {
        *head = node->next;
    }
}
