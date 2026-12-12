#include "common.h"

s32 PsyqStrcmp(const char *left, const char *right) {
    if (left == 0 || right == 0) {
        if (left == right) {
            return 0;
        }
        if (left == 0) {
            return -1;
        }
        return 1;
    }
    while (*left == *right++) {
        if (*left++ == 0) {
            return 0;
        }
    }
    return *left - right[-1];
}
