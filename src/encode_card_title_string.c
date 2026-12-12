#include "psyq_memory.h"
#include "card_title.h"

void encodeCardTitleString(const u8 *source, u8 *destination) {
    u16 i;
    PsyqBzero(destination, CARD_TITLE_BYTES);
    if (source[0] != 0) {
        i = 0;
        do {
            u32 code = encodeCardTitleCharacter(source[(u16)i]);
            i = i + 1;
            *destination = code >> 8;
            destination++;
            *destination = code;
            destination++;
        } while (source[(u16)i] != 0);
    }
}
