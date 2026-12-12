#include "entity_storage.h"

void updateEntityList(EntityHeader *head) {
    EntityHeader *p;
    EntityHeader *next;

    /* Complete all update callbacks before unlinking any node. */
    p = head;
    if (p != 0) {
        do {
            if (p->pendingRemoval == 0) {
                EntityCallback fp = p->update;
                if (fp != 0) {
                    fp(entityPayloadFromHeader(p));
                }
            }
            p = p->next;
        } while (p != 0);
    }
    p = head;
    while (p != 0) {
        next = p->next;
        if (p->pendingRemoval == 0) {
            if (p->draw != 0 || p->hasCollisionHandler != 0) {
                registerEntityInTile(p);
            }
        } else {
            destroyEntityHeader(p);
        }
        p = next;
    }
}
