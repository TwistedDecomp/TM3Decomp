#include "battle_state.h"

void setDelayedWord(void *address, s32 value) {
    *(s32 *)address = value;
}
