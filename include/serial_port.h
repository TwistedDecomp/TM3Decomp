#ifndef TM3_SERIAL_PORT_H
#define TM3_SERIAL_PORT_H

#include "common.h"
typedef struct {
    s32 pending;
    u8 *buffer;
    s32 size;
    s32 status;
} SerialRequest;
typedef struct {
    u8 data;
    u8 reserved1[3];
    u16 status, reserved6, mode, control, reservedC, baud;
} SerialPort;
typedef struct {
    u32 status, mask;
} InterruptRegisters;
typedef s32 (*CombWaitCallbackFn)(s32 operation, s32 poll);
extern volatile InterruptRegisters *serialInterruptRegisters;
extern CombWaitCallbackFn D_800D8270;
extern volatile SerialRequest serialTransmitRequest;
extern volatile SerialRequest serialReceiveRequest;
extern volatile SerialPort *serialPort;

s32 beginSerialReceive(u8 *buffer, s32 size);
s32 beginSerialTransmit(u8 *buffer, s32 size);

#endif
