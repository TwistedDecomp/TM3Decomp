// @STATE: TRUE MATCH (cont.190) — REAL PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32) + '-O2 -G 8', no recipes.
#include "entity_storage.h"

s32 entityListContainsHeader(EntityHeader *item, EntityHeader *list) {
    while (list != 0) {
        if (list == item) {
            return 1;
        }
        list = list->next;
    }
    return 0;
}
