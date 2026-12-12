#include "serial_port.h"

extern s16 D_80087B60[];
extern s32 EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern s32 ResetGraph(s32 mode);

volatile SerialPort D_800D8260;
CombWaitCallbackFn D_800D8270;
volatile SerialRequest serialTransmitRequest;
volatile SerialRequest serialReceiveRequest;

s32 _comb_control(u32 cmd, u32 sub, u32 val) {
    s32 ret = 0;

    switch (cmd) {
    case 0:
        switch (sub) {
        case 0:
            ret = serialPort->status;
            break;
        case 1:
            ret = (serialPort->control >> 1) & 1;
            if (serialPort->control & 0x20) {
                ret |= 2;
            }
            break;
        case 2:
            ret = D_800D8260.mode;
            break;
        case 3:
            ret = 0x1FA400 / (s32)D_800D8260.baud;
            break;
        case 4:
            ret = 1;
            break;
        case 5:
            if (val == 0) {
                ret = serialTransmitRequest.size;
            } else {
                ret = serialReceiveRequest.size;
            }
            break;
        case 6:
            if (val == 0) {
                ret = serialTransmitRequest.pending != 0;
            } else {
                ret = serialReceiveRequest.pending != 0;
            }
            break;
        }
        break;

    case 1:
        switch (sub) {
        case 0:
            break;
        case 1:
            D_800D8260.control = serialPort->control & 0xFFDD;
            D_800D8260.control |= ((val & 1) ? 2 : 0) | ((val & 2) ? 0x20 : 0);
            serialPort->control = D_800D8260.control;
            break;
        case 2:
            D_800D8260.mode = val;
            serialPort->mode = D_800D8260.mode;
            break;
        case 3: {
            u32 div = 0x1FA400U / val;
            if (0x1FA400U % val != 0) {
                ret = -1;
                break;
            }
            D_800D8260.baud = div;
            serialPort->baud = D_800D8260.baud;
            serialPort->control |= 0x10;
            break;
        }
        case 4:
            if (val - 1 < 8) {
                ret = D_80087B60[val];
                if (ret < 0) {
                    break;
                }
                D_800D8260.control &= 0xFCFF;
                D_800D8260.control |= ret;
                serialPort->control = D_800D8260.control;
            }
            break;
        }
        break;

    case 2:
        switch (sub) {
        case 0: {
            s32 crit = EnterCriticalSection();
            serialPort->control |= 0x50;
            serialPort->mode = D_800D8260.mode;
            serialPort->control = D_800D8260.control;
            serialPort->baud = D_800D8260.baud;
            serialPort->control |= 0x10;
            ret = 0;
            if (crit == 1) {
                ExitCriticalSection();
            }
            break;
        }
        case 1:
            serialPort->control |= 0x10;
            ret = 0;
            break;
        case 2: {
            s32 crit = EnterCriticalSection();
            serialPort->control &= 0xFBFF;
            serialTransmitRequest.pending = 0;
            serialTransmitRequest.size = 0;
            if (crit == 1) {
                ExitCriticalSection();
            }
            break;
        }
        case 3: {
            s32 crit = EnterCriticalSection();
            serialPort->control &= 0xF7DF;
            serialReceiveRequest.pending = 0;
            serialReceiveRequest.size = 0;
            if (crit == 1) {
                ExitCriticalSection();
            }
            break;
        }
        }
        break;

    case 3:
        switch (sub) {
        case 0:
            if (val != 0) {
                serialPort->control |= 0x20;
            } else {
                serialPort->control &= 0xFFDF;
            }
            break;
        case 1:
            if (serialPort->status & 0x100) {
                ret = 1;
            }
            break;
        }
        break;

    case 4:
        if (sub == 0) {
            CombWaitCallbackFn *cb = &D_800D8270;
            ret = (s32)*cb;
            *cb = (CombWaitCallbackFn)val;
        }
        break;

    case 5:
        if (sub == 0) {
            ResetGraph(5);
        }
        break;
    }

    return ret;
}
