#include "format_spec.h"

extern u8 formatScratchEnd[];
extern const u8 uppercaseHexDigits[];
extern const u8 lowercaseHexDigits[];

extern s32 PsyqStrlen(const s8 *s);
extern void *PsyqMemchr(u8 *p, u8 c, s32 n);
extern u8 *PsyqMemmove(void *dst, const u8 *src, s32 n);

/* Each promoted argument occupies one word in the PS1 calling convention. */
#define NEXT_ARG(ap, type) (((type *)((ap) += sizeof(type)))[-1])

s32 formatGameString(char *dst, const char *fmt, char *arguments) {
    s32 count = 0;
    s32 conversion;
    FormatSpec spec;
    u8 *text;
    s32 length;
    u32 value;
    const u8 *digits;

    conversion = *(const u8 *)fmt;
    while (conversion != 0) {
        if (conversion != '%') {
            dst[count++] = (char)conversion;
            goto next;
        }

        spec = defaultFormatSpec;

        for (;;) {
            fmt++;
            conversion = *(const u8 *)fmt;
            if (conversion == '-') {
                spec.leftAlign = 1;
                continue;
            }
            if (conversion == '+') {
                spec.showPlus = 1;
                continue;
            }
            if (conversion == ' ') {
                spec.sign = ' ';
                continue;
            }
            if (conversion == '#') {
                spec.alternate = 1;
                continue;
            }
            if (conversion == '0') {
                spec.zeroPad = 1;
                continue;
            }
            break;
        }

        if (conversion == '*') {
            spec.width = NEXT_ARG(arguments, s32);
            if (spec.width < 0) {
                spec.width = 0u - (u32)spec.width;
                spec.leftAlign = 1;
            }
            fmt++;
            conversion = *(const u8 *)fmt;
        } else {
            while ((u8)(conversion - '0') < 10u) {
                spec.width = (u32)spec.width * 10 + (conversion - '0');
                fmt++;
                conversion = *(const u8 *)fmt;
            }
        }

        if (conversion == '.') {
            fmt++;
            conversion = *(const u8 *)fmt;
            if (conversion == '*') {
                spec.precision = NEXT_ARG(arguments, s32);
                fmt++;
                conversion = *(const u8 *)fmt;
            } else {
                while ((u8)(conversion - '0') < 10u) {
                    spec.precision = (u32)spec.precision * 10 + (conversion - '0');
                    fmt++;
                    conversion = *(const u8 *)fmt;
                }
            }
            if (spec.precision >= 0)
                spec.hasPrecision = 1;
        }

        text = &formatScratchEnd[0];
        if (spec.leftAlign)
            spec.zeroPad = 0;

    redispatch:
        switch (conversion) {
        case 'h':
            spec.shortArgument = 1;
            fmt++;
            conversion = *(const u8 *)fmt;
            goto redispatch;
        case 'l':
            spec.longArgument = 1;
            fmt++;
            conversion = *(const u8 *)fmt;
            goto redispatch;
        case 'L':
            spec.capitalL = 1;
            fmt++;
            conversion = *(const u8 *)fmt;
            goto redispatch;

        case 'd':
        case 'i': {
            if (spec.longArgument)
                value = NEXT_ARG(arguments, long);
            else
                value = NEXT_ARG(arguments, int);
            if (spec.shortArgument)
                value = (s32)(s16)value;
            if ((s32)value < 0) {
                value = 0u - value;
                spec.sign = '-';
            } else if (spec.showPlus)
                spec.sign = '+';
            goto dec_convert;
        }

        case 'u': {
            if (spec.longArgument)
                value = NEXT_ARG(arguments, unsigned long);
            else
                value = NEXT_ARG(arguments, unsigned int);
            if (spec.shortArgument)
                value &= 0xFFFF;
            spec.sign = 0;
        dec_convert:
            if (!spec.hasPrecision) {
                if (spec.zeroPad) {
                    spec.precision = spec.width;
                    if (spec.sign)
                        spec.precision = (u32)spec.width - 1;
                }
                if (spec.precision <= 0)
                    spec.precision = 1;
            }
            for (length = 0; value != 0; ) {
                u32 q = value / 10;
                u32 d = value % 10;
                *--text = (u8)(d + '0');
                length++;
                value = q;
            }
            while (length < spec.precision) {
                *--text = '0';
                length++;
            }
            if (spec.sign) {
                *--text = spec.sign;
                length++;
            }
            goto output;
        }

        case 'o': {
            if (spec.longArgument)
                value = NEXT_ARG(arguments, unsigned long);
            else
                value = NEXT_ARG(arguments, unsigned int);
            if (spec.shortArgument)
                value &= 0xFFFF;
            if (!spec.hasPrecision) {
                if (spec.zeroPad)
                    spec.precision = spec.width;
                if (spec.precision <= 0)
                    spec.precision = 1;
            }
            for (length = 0; value != 0; ) {
                *--text = (u8)((value & 0x7) + '0');
                value >>= 3;
                length++;
            }
            if (spec.alternate && length != 0 && *text != '0') {
                *--text = '0';
                length++;
            }
            while (length < spec.precision) {
                *--text = '0';
                length++;
            }
            goto output;
        }

        case 'p':
            spec.precision = 8;
            spec.longArgument = 1;
            spec.hasPrecision = 1;
        case 'X':
            digits = uppercaseHexDigits;
            goto hex_convert;
        case 'x':
            digits = lowercaseHexDigits;
        hex_convert:
            if (spec.longArgument)
                value = NEXT_ARG(arguments, unsigned long);
            else
                value = NEXT_ARG(arguments, unsigned int);
            if (spec.shortArgument)
                value &= 0xFFFF;
            if (!spec.hasPrecision) {
                if (spec.zeroPad) {
                    spec.precision = spec.width;
                    if (spec.alternate)
                        spec.precision = (u32)spec.width - 2;
                }
                if (spec.precision <= 0)
                    spec.precision = 1;
            }
            for (length = 0; value != 0; ) {
                *--text = digits[value & 0xF];
                value >>= 4;
                length++;
            }
            while (length < spec.precision) {
                *--text = '0';
                length++;
            }
            if (spec.alternate) {
                *--text = conversion;
                *--text = '0';
                length += 2;
            }
            goto output;

        case 'c':
            *--text = (u8)NEXT_ARG(arguments, s32);
            length = 1;
            goto output;

        case 's': {
            text = NEXT_ARG(arguments, u8 *);
            /* Alternate strings carry their length in the first byte. */
            if (spec.alternate) {
                length = *text;
                text++;
                if (spec.hasPrecision) {
                    if (spec.precision < length)
                        length = spec.precision;
                }
                goto output;
            }
            if (!spec.hasPrecision) {
                length = PsyqStrlen((const s8 *)text);
                goto output;
            }
            {
                u8 *q = PsyqMemchr(text, 0, spec.precision);
                if (q != 0) {
                    length = q - text;
                    goto output;
                }
                length = spec.precision;
                goto output;
            }
        }

        case 'n':
            text = NEXT_ARG(arguments, u8 *);
            if (spec.shortArgument)
                *(short *)text = (short)count;
            else if (spec.longArgument)
                *(long *)text = count;
            else
                *(int *)text = count;
            goto next;

        default:
            if (conversion != '%')
                goto done;
            dst[count++] = (char)conversion;
            goto next;
        }

    output:
        if (length < spec.width && !spec.leftAlign) {
            while (length < spec.width) {
                dst[count++] = ' ';
                spec.width--;
            }
        }
        PsyqMemmove(dst + count, text, length);
        count += length;
        while (length < spec.width) {
            dst[count++] = ' ';
            length++;
        }

    next:
        fmt++;
        conversion = *(const u8 *)fmt;
    }

done:
    dst[count] = '\0';
    return count;
}
