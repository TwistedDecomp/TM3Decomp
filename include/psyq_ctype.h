#ifndef TM3_PSYQ_CTYPE_H
#define TM3_PSYQ_CTYPE_H

/* Character flags and table indexing from PsyQ 4.4 CTYPE.H. */
extern char _ctype_[];
enum {
    PSYQ_UPPER = 0x01, PSYQ_LOWER = 0x02, PSYQ_DIGIT = 0x04,
    PSYQ_PUNCT = 0x10, PSYQ_BLANK = 0x80
};
#define PSYQ_CHAR_FLAGS(c) ((_ctype_ + 1)[(unsigned char)(c)])
#define isupper(c) (PSYQ_CHAR_FLAGS(c) & PSYQ_UPPER)
#define islower(c) (PSYQ_CHAR_FLAGS(c) & PSYQ_LOWER)
#define isdigit(c) (PSYQ_CHAR_FLAGS(c) & PSYQ_DIGIT)
#define isprint(c) (PSYQ_CHAR_FLAGS(c) & (PSYQ_UPPER | PSYQ_LOWER | PSYQ_DIGIT | PSYQ_PUNCT | PSYQ_BLANK))

#endif
