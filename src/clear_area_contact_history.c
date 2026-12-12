#include "heap_block.h"
#include "entity_list.h"


void clearAreaContactHistory(AreaContactNode **head) {
    AreaContactNode *current = *head;
    while (current) {
        AreaContactNode *next = current->next;
        freeHeapBlock(current);
        current = next;
    }
    *head = 0;
}
