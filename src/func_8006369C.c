#include "serial_port.h"

#define COMB_FE     0x20
#define COMB_OE     0x10
#define COMB_PERROR 0x08
#define COMB_RXRDY  0x02
#define COMB_TXRDY  0x01

#define HwSIO       0xF000000B
#define EvSpCOMP    0x0400
#define EvSpTXCOMP  0x0800
#define EvSpERROR   0x8000

extern volatile u32 *D_80087B48;
extern s16 D_80087B74[4];
extern volatile SerialPort D_800D8260;

extern void DeliverEvent(u32 event, s32 spec);

s32 HandleSio(void) {
    if (serialInterruptRegisters->status & 0x100) {
        serialInterruptRegisters->status = ~0x100;
    }

    if (serialPort->status & (COMB_FE | COMB_OE | COMB_PERROR)) {
        u16 control;
        serialPort->control &= ~0x820;
        serialReceiveRequest.size = 0;
        serialReceiveRequest.pending = 0;
        control = serialPort->control;
        serialPort->control = 0x50;
        serialPort->mode = D_800D8260.mode;
        serialPort->baud = D_800D8260.baud;
        serialPort->control |= 0x10;
        DeliverEvent(HwSIO, EvSpERROR);
        return 0;
    }

    if (serialReceiveRequest.pending && serialReceiveRequest.size && (serialPort->status & COMB_RXRDY)) {
        s32 len = D_80087B74[(D_800D8260.control & 0x300) >> 8];
        switch (len) {
        case 1:
            *serialReceiveRequest.buffer = serialPort->data;
            break;
        case 2:
            serialReceiveRequest.buffer[0] = serialPort->data;
            serialReceiveRequest.buffer[1] = serialPort->data;
            break;
        case 4:
            *(u32 *)serialReceiveRequest.buffer = *D_80087B48;
            break;
        case 8:
            ((u32 *)serialReceiveRequest.buffer)[0] = *D_80087B48;
            ((u32 *)serialReceiveRequest.buffer)[1] = *D_80087B48;
            break;
        }
        serialReceiveRequest.buffer += len;
        serialReceiveRequest.size -= len;
        if (serialReceiveRequest.size == 0) {
            serialReceiveRequest.pending = 0;
            serialPort->control &= ~0x820;
            DeliverEvent(HwSIO, EvSpCOMP);
        }
        serialPort->control ^= 2;
    }

    if (serialTransmitRequest.pending && (serialPort->status & COMB_TXRDY) &&
        ((serialPort->status & 0x80) == serialTransmitRequest.status)) {
        if (serialTransmitRequest.size == 0) {
            serialTransmitRequest.pending = 0;
            DeliverEvent(HwSIO, EvSpTXCOMP);
        } else {
            serialTransmitRequest.status ^= 0x80;
            serialPort->data = *serialTransmitRequest.buffer;
            serialTransmitRequest.buffer++;
            serialTransmitRequest.size--;
            serialPort->control |= 0x400;
        }
    }

    serialPort->control |= 0x10;
    return 0;
}
