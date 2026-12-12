#include "movie_overlay.h"

enum MovieRelocation {
    RELOC_WORD,
    RELOC_HIGH,
    RELOC_LOW,
    RELOC_JUMP
};

void relocateMovieOverlay(u8 *base, const u32 *relocations) {
    while (*relocations != 0xFFFFFFFFU) {
        u32 entry = *relocations++;
        u8 *target = base + (entry & ~3U);

        switch (entry & 3) {
        case RELOC_WORD:
            *(u32 *)target += (u32)base;
            break;
        case RELOC_HIGH:
            *(u16 *)target = ((u32)base + *relocations++ + 0x8000U) >> 16;
            break;
        case RELOC_LOW:
            *(u16 *)target += (u32)base;
            break;
        case RELOC_JUMP:
            /* The jump operand holds bits 27 through 2 of the address. */
            *(u32 *)target += ((u32)base << 4) >> 6;
            break;
        }
    }
}
