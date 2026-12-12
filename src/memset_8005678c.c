#include "psyq_memory.h"

void *memset(void *destination, s32 value, u32 size) {
    u8 *cursor = destination;
    u8 *start;
    /* LIBC2 tests the count as a signed word. */
    s32 count = size;

    if (!cursor || count <= 0)
        return 0;
    start = cursor;
    do {
        *cursor++ = (u8)value;
    } while (--count > 0);
    return start;
}
