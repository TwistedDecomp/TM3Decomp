#include "pad_alignment.h"

u8 PadInfoComb(s32 socket, s32 row, s32 column) {
    PadPort *port = _padFuncPort2Info(socket);
    PadCombination *entry;

    if (row < 0)
        return port->combinationCount;
    if (row < port->combinationCount) {
        entry = &port->combinations[row];
        if (column < 0)
            return entry->count;
        if (column < entry->count)
            return entry->indices[column];
        return 0;
    }
    return 0;
}
