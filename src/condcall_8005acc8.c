#include "libc2_output_buffer.h"

void _putchar_flash(void) {
    if (bcnt > 0) {
        write(1, pbuf, bcnt);
        bcnt = 0;
    }
}
