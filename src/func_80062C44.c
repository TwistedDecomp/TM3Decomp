#include "serial_port.h"

#define COMB_FE     0x20
#define COMB_OE     0x10
#define COMB_PERROR 0x08
#define COMB_RXRDY  0x02

#define HwSIO       0xF000000B
#define EvSpTIMOUT  0x0100
#define EvSpERROR   0x8000

extern volatile SerialPort D_800D8260;
extern s16 D_80087B74[4];
extern void DeliverEvent(u32 event, s32 spec);

s32 SioSyncroRead(u8 *buffer, s32 size) {
    s32 total = size;
    s32 polls = 0;
    s32 inPacket;
    s32 packetSize;

    if (serialReceiveRequest.pending) {
        return -1;
    }
    packetSize = D_80087B74[(D_800D8260.control & 0x300) >> 8];
    serialReceiveRequest.size = size;
    serialReceiveRequest.buffer = buffer;
    serialReceiveRequest.pending = 0;
    serialPort->control |= 0x20;

    inPacket = 0;
    while (serialReceiveRequest.size) {
        if (serialPort->status & (COMB_FE | COMB_OE | COMB_PERROR)) {
            u16 control = serialPort->control;
            serialPort->control = 0x50;
            serialPort->mode = D_800D8260.mode;
            serialPort->baud = D_800D8260.baud;
            serialPort->control |= 0x10;
            serialPort->control = control;
            serialPort->control &= ~0x20;
            DeliverEvent(HwSIO, EvSpERROR);
            return total - serialReceiveRequest.size;
        }
        while (!(serialPort->status & COMB_RXRDY)) {
            if (D_800D8270 && !D_800D8270(1, polls++)) {
                serialPort->control &= ~0x20;
                DeliverEvent(HwSIO, EvSpTIMOUT);
                return total - serialReceiveRequest.size;
            }
        }
        *serialReceiveRequest.buffer = serialPort->data;
        serialReceiveRequest.buffer++;
        serialReceiveRequest.size--;
        if (++inPacket == packetSize) {
            serialPort->control ^= 2;
            inPacket = 0;
        }
    }
    serialPort->control &= ~0x20;

    return total - serialReceiveRequest.size;
}
