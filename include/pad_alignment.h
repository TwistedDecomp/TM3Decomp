#ifndef TM3_PAD_ALIGNMENT_H
#define TM3_PAD_ALIGNMENT_H

#include "common.h"

typedef struct PadPort PadPort;
typedef struct {
    u8 function, subtype, size, current, sign;
} Actuator;

typedef struct {
    u8 count, reserved[3];
    u8 *indices;
} PadCombination;

struct PadPort {
    u16 *modes;
    Actuator *actuators;
    PadCombination *combinations;
    PadPort *subports, *parent;
    void (*prepare)(PadPort *);
    s32 (*finish)(PadPort *);
    u8 reserved1C[4];
    u8 *alignment;
    u8 inlineCommandData[4];
    u8 *actuatorData;
    u8 *commandData;
    u8 *readBuffer;
    u8 actuatorDataSize;
    u8 readSize;
    u8 commandSize, command;
    u8 response38, response39;
    u8 reserved3A[2];
    u8 *volatile responseBuffer;
    u8 *transferBuffer;
    u8 responseIndex, transferred;
    u8 requestState;
    u8 requestIndex, requestPart;
    u8 state;
    u8 retryCount, reserved4B;
    s32 modeInfo;
    u8 reserved50;
    u8 mode, lock, sameMode;
    u8 reserved54[3];
    u8 actuatorEnabled[6];
    u8 aligned[6];
    u8 workspace[128];
    u8 modeCount, currentMode, reservedE5;
    u16 modeId;
    u8 controllerType;
    u8 actuatorCount, combinationCount, statusEB;
    u16 combinationStorageBytes, confirmationValue;
};

s32 _padInitSioMode(PadPort *port);
void stepPadSerialTransfer(PadPort *port);
s32 _padSioRW(PadPort *port, s32 command);
s32 _padSioRW2(PadPort *port, s32 byte);
extern s32 (*_padFuncGetTxd)(PadPort *port, s32 selector);
extern PadPort *(*_padFuncPort2Info)(s32 socket);
extern s32 (*D_80087BEC)(PadPort *port);
extern s32 (*_padFuncChkEng)(PadPort *port);
extern void (*D_80087BF4)(PadPort *port);

static inline s32 padModeBytes(PadPort *port) {
    return ((port->modeCount + 1) >> 1) << 2;
}

static inline s32 padActuatorBytes(PadPort *port) {
    return (port->actuatorCount * (s32)sizeof(Actuator) + 3) & 0xFFC;
}

static inline void setPadCommandByte(PadPort *port, u8 command, u8 byte) {
    port->command = command;
    port->commandData = port->inlineCommandData;
    port->inlineCommandData[0] = byte;
    port->commandSize = 1;
}

s32 mtapSendAuto(PadPort *port);
void _padSendAtLoadInfo(PadPort *port);
void _padCmdParaMode(PadPort *port, u8 byte);
void preparePadCommand4B(PadPort *port);
void preparePadModelQuery(PadPort *port);
void preparePadModeQuery(PadPort *port, u8 byte);
void preparePadActuatorQuery(PadPort *port, u8 byte);
void preparePadCombinationQuery(PadPort *port, u8 byte);
void mtapRecvAuto(PadPort *port);
void _mtapFailAuto(PadPort *port, s32 result);
s32 _padRecvAtLoadInfo(PadPort *port);
s32 _padGetActSize(PadPort *port);
s32 _padLoadActInfo(PadPort *port, u8 *workspace);
void sendAtLoadAct(PadPort *port);
s32 recvAtLoadAct(PadPort *port);
s32 mtapChkEngCmd(PadPort *port);
s32 _padSetActAlign(PadPort *port, u8 *alignment);
s32 _padSetMainMode(PadPort *port, u8 mode, u8 lock);
void sendAtMainMode(PadPort *port);
s32 recvAtMainMode(PadPort *port);
void _padSetCmd(PadPort *port, u8 command, u8 *data, u8 size);
void _padSetAct(PadPort *port, u8 *data, s32 size);
void preparePadAlignment(PadPort *port);
s32 finishPadAlignment(PadPort *port);

#endif
