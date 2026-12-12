#include "heap_block.h"
#include "entity_list.h"

s32 insertUniqueEntity(AreaContactNode **list, struct Entity *entity) {
    AreaContactNode *current, *node, *old;
    AreaContactNode **head = list;

    for (current = *head; current; current = current->next) {
        if (current->entity == entity) {
            return 0;
        }
    }
    node = allocateHeapBlock(sizeof(*node));
    if (!node) {
        return 0;
    }
    old = *head;
    node->entity = entity;
    node->next = old;
    *head = node;
    return 1;
}
