#include "psyq_ctype.h"
int PsyqTolower(int input) {
    signed char ch = input;

    if (isupper(ch)) {
        ch = ch + ('a' - 'A');
    }
    return ch;
}
