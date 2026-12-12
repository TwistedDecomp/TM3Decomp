#include "serial_port.h"

enum { READ = 1, WRITE = 2, FASYNC = 0x8000 };
enum { EIO = 5, EBUSY = 16, EINVAL = 22 };

typedef struct {
    s32 flags, unit;
    u8 *buffer;
    u32 count, offset;
    s32 fsType, error;
} IoBlock;

extern s32 SioSyncroRead(u8 *buffer, s32 size);
extern s32 SioSyncroWrite(u8 *buffer, s32 size);

s32 serialDeviceIo(IoBlock *io, s32 operation) {
    s32 count;
    io->error = 0;
    if (operation == READ) {
        if (io->flags & FASYNC) {
            if (beginSerialReceive(io->buffer, io->count)) {
                io->error = EBUSY;
                return -1;
            }
            return 0;
        }
        count = SioSyncroRead(io->buffer, io->count);
    } else if (operation == WRITE) {
        if (io->flags & FASYNC) {
            if (beginSerialTransmit(io->buffer, io->count)) {
                io->error = EBUSY;
                return -1;
            }
            return 0;
        }
        count = SioSyncroWrite(io->buffer, io->count);
    } else {
        goto invalid;
    }
    if (count < 0)
        io->error = EIO;
    return count;
invalid:
    io->error = EINVAL;
    return -1;
}
