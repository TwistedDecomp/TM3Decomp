#include "entity_storage.h"

void destroyEntityList(EntityHeader **head) {
    EntityHeader *entity;
    EntityHeader *next;
    s32 pass;

    if (*head == 0) {
        return;
    }
    pass = 0;
    do {
        if (pass == 4) {
            *head = 0;
            return;
        }
        entity = *head;
        while (entity != 0) {
            next = entity->next;
            destroyEntityHeader(entity);
            entity = next;
        }
        pass++;
    } while (*head != 0);
}
