#include "game_random.h"
#include "controller_output.h"
#include "input_slot.h"

/* State and query values from PsyQ 4.4 LIBPAD.H. */
enum {
    PadStateDiscon, PadStateFindPad, PadStateFindCTP1, PadStateFindCTP2,
    PadStateReqInfo, PadStateExecCmd, PadStateStable
};
enum { InfoModeCurExID = 2 };

extern u8 rumbleActuatorChannels[6];
extern s32 PadGetState(s32 socket);
extern s32 PadInfoMode(s32 socket, s32 which, s32 index);
extern s32 PadSetActAlign(s32 socket, u8 *alignment);
extern void PadSetAct(s32 socket, u8 *data, s32 size);

#define PORT_INDEX(socket) (((socket) >> 4) * 4 + ((socket) & 15))

#define SET_SLOT_ANALOG(index, first, second) \
    { \
        ((u16 *)&controllerInputSlots[index].analog)[0] = (first); \
        ((u16 *)&controllerInputSlots[index].analog)[1] = (second); \
    }

s32 decodeControllerPacket(s32 socket, const ControllerReply *packet, s32 index, s32 count) {
    s32 port;
    u16 buttons;
    u32 rawButtons;
    s32 i;

    if (packet->header.type == 0x80) {
        for (i = 0; i < MULTITAP_SLOTS && index < count; ++i) {
            index = decodeControllerPacket(socket + i, &((const MultitapReply *)packet)->slots[i], index, count);
        }
        return index;
    }

    switch (PadGetState(socket)) {
    case PadStateDiscon:
        port = PORT_INDEX(socket);
        controllerMotorOutputs[port].needsAlignment = 1;
        return index;
    case PadStateFindPad:
        port = PORT_INDEX(socket);
        controllerMotorOutputs[port].needsAlignment = 1;
        return index + 1;
    case PadStateFindCTP1:
    case PadStateFindCTP2:
    case PadStateReqInfo:
    case PadStateExecCmd:
        break;
    case PadStateStable:
        if (!PadInfoMode(socket, InfoModeCurExID, 0)) {
            break;
        }
        port = PORT_INDEX(socket);
        if (controllerMotorOutputs[port].needsAlignment) {
            PadSetActAlign(socket, rumbleActuatorChannels);
            PadSetAct(socket, controllerMotorOutputs[port].motorCommand, sizeof(controllerMotorOutputs[port].motorCommand));
            controllerMotorOutputs[port].needsAlignment = 0;
        }
        if (!controllerMotorOutputs[port].enabled) {
            break;
        }
        if ((u32)getBattleFrameNumber() >= (u32)controllerMotorOutputs[port].smallMotorStopFrame) {
            controllerMotorOutputs[port].motorCommand[SMALL_MOTOR] = 0;
            controllerMotorOutputs[port].smallMotorStopFrame = -1;
        }
        if ((u32)getBattleFrameNumber() < (u32)controllerMotorOutputs[port].nextUpdateFrame) {
            break;
        }
        if ((u32)getBattleFrameNumber() >= (u32)controllerMotorOutputs[port].rampEndFrame) {
            controllerMotorOutputs[port].nextUpdateFrame = -1;
            controllerMotorOutputs[port].motorCommand[LARGE_MOTOR] = 0;
            controllerMotorOutputs[port].priority = 0xFF;
        } else {
            u32 elapsed = (u32)getBattleFrameNumber() - controllerMotorOutputs[port].rampStartFrame;
            controllerMotorOutputs[port].motorCommand[LARGE_MOTOR] =
                (u8)controllerMotorOutputs[port].initialValue + ((controllerMotorOutputs[port].rampStep * elapsed) >> 12);
            controllerMotorOutputs[port].nextUpdateFrame = getBattleFrameNumber() + 1;
        }
        break;
    }

    controllerInputSlots[index].disconnectedFrames = 0;
    controllerInputSlots[index].bindingProfile = 0;
    controllerInputSlots[index].packetType = packet->header.type;
    controllerInputSlots[index].portAddress = socket;
    controllerInputSlots[index].previousButtons = controllerInputSlots[index].inputFlags;
    rawButtons = ~((packet->buttonsHigh << 8) | packet->buttonsLow);
    buttons = rawButtons;
    switch (controllerInputSlots[index].packetType) {
    case 0x23:
        SET_SLOT_ANALOG(index, packet->analog[0], packet->analog[1]);
        if (controllerInputSlots[index].analog.bytes[3] >= 0x61) {
            buttons = rawButtons | 4;
        }
        if (buttons & 0x20) {
            buttons = (buttons | 0x40) & 0xFFDE;
        }
        controllerInputSlots[index].bindingProfile = 1;
        break;
    case 0x73:
        SET_SLOT_ANALOG(index, packet->analog[0], packet->analog[1]);
        controllerInputSlots[index].bindingProfile = 2;
        break;
    case 0x41:
        SET_SLOT_ANALOG(index, 0, 0);
        break;
    }
    controllerInputSlots[index++].inputFlags = buttons;
    return index;
}
