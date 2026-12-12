#include "common.h"

s32 equalPasswordButtonSequences(const u16 *left, const u16 *right) {
    while (*left) {
        if (!*right) {
            break;
        }
        if (*left != *right) {
            break;
        }
        ++left;
        ++right;
    }
    if (*left == 0) {
        if (*right == 0) {
            return 1;
        }
    }
    return 0;
}
