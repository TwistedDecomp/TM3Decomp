#include "psyq_ctype.h"
int PsyqToupper(int input) {
    signed char ch = input;

    if (islower(ch)) {
        ch = ch - ('a' - 'A');
    }
    return ch;
}
