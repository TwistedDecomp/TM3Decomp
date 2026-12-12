#ifndef TM3_INPUT_SLOT_H
#define TM3_INPUT_SLOT_H

#include "common.h"

typedef struct {
    u16 inputFlags;
    union {
        u8 bytes[4];
        u16 words[2];
    } analog;
    u16 previousButtons;
    u16 buttons;
    u16 flagsA;
    u8 packetType;
    u8 bindingProfile;
    s8 portAddress;
    u8 reservedF;
    s32 idleFrames;
    s32 disconnectedFrames;
} InputSlot;

enum { CONTROLLER_PORTS = 2, CONTROLLER_SLOTS = 8, MULTITAP_SLOTS = 4 };

typedef struct {
    u8 status, type;
} ControllerPacketHeader;

typedef struct {
    ControllerPacketHeader header;
    u8 buttonsHigh, buttonsLow; /* Active low on the wire. */
    u16 analog[2];
} ControllerReply;

typedef struct {
    ControllerPacketHeader header;
    ControllerReply slots[MULTITAP_SLOTS];
} MultitapReply;

typedef union {
    ControllerReply controller;
    MultitapReply multitap;
} ControllerPortPacket;

extern ControllerPortPacket controllerPortPackets[CONTROLLER_PORTS];
s32 decodeControllerPacket(s32 socket, const ControllerReply *packet, s32 index, s32 count);
void initializeControllerPorts(void);
void resetControllerInputSlots(void);
extern InputSlot controllerInputSlots[CONTROLLER_SLOTS];
u32 pollControllerInputs(InputSlot *slots, s32 count);

#endif
