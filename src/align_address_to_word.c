#include "heap_block.h"

void alignAddressToWord(u8 **address) {
    u8 *current = *address;
    u8 *next;
    if (((u32)current & 3) == 0)
        return;
    do {
        next = current + 1;
        *address = next;
        current = next;
    } while ((u32)current & 3);
}
