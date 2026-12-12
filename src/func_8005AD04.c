#include "libc2_output_buffer.h"
#include "psyq_ctype.h"

void _putchar(s32 character);

static inline void bufferOutputCharacter(s8 character) {
    switch (character) {
    case '\n':
        _putchar('\r');
        column = 0;
        break;
    case '\t':
        for (;;) {
            _putchar(' ');
            if ((column & 7) == 0)
                return;
        }
    default:
        if (((s8 *)(_ctype_ + 1))[(u8)character] & (PSYQ_UPPER | PSYQ_LOWER | PSYQ_DIGIT | PSYQ_PUNCT | PSYQ_BLANK))
            column = (u32)column + 1;
    }

    if (bcnt >= 32) {
        write(1, pbuf, bcnt);
        bcnt = 0;
    }
    pbuf[bcnt++] = character;
}

void putchar(char character) {
    bufferOutputCharacter(character);
    if (bcnt > 0) {
        write(1, pbuf, bcnt);
        bcnt = 0;
    }
}
