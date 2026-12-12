#include "common.h"

extern char D_800891A0[];
extern void _putchar(s32 character);
extern void _putchar_flash(void);

void puts(char *text) {
    s8 character;
    if (!text)
        text = D_800891A0;
    while ((character = (s8)*text++) != 0)
        _putchar(character);
    _putchar_flash();
}
