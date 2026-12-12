#include "draw_sync.h"

extern u8 D_80080E52[];
extern char D_80088B48[];
extern s32 (*D_80080E4C)(const char *format, ...);

u32 DrawSyncCallback(DrawCallback callback) {
    u8 *state = D_80080E52;
    u32 previous;

    if (state[0] >= 2) {
        D_80080E4C(D_80088B48, (u32)callback);
    }
    previous = *(u32 *)(state + 10);
    *(u32 *)(state + 10) = (u32)callback;
    return previous;
}
