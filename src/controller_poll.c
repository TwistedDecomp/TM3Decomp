#include "input_slot.h"

u32 pollControllerInputs(InputSlot *slots, s32 count) {
    s32 index, port;
    ControllerPortPacket *packet;
    InputSlot *slot;

    port = index = 0;
    packet = controllerPortPackets;
    for (;;) {
        if (index >= count)
            goto updateButtons;
        index = decodeControllerPacket(port << 4, &packet->controller, index, count);
        ++port;
        ++packet;
        if (port >= CONTROLLER_PORTS)
            break;
    }
    if (index < count) {
        s32 disconnectedPort = -1;
        InputSlot *unused = (InputSlot *)(index * sizeof(*slots) + (u32)slots);
        do {
            unused->packetType = 0;
            unused->bindingProfile = 0;
            unused->inputFlags = 0;
            unused->previousButtons = 0;
            unused->buttons = 0;
            unused->flagsA = 0;
            unused->portAddress = disconnectedPort;
            unused->analog.bytes[0] = 0;
            unused->analog.bytes[2] = 0;
            ++unused->disconnectedFrames;
            ++index;
            ++unused;
        } while (index < count);
    }
updateButtons:
    port = 0;
    if (count > 0) {
        slot = slots;
        do {
            slot->buttons = slot->inputFlags & ~slot->previousButtons;
            slot->flagsA = slot->previousButtons & ~slot->inputFlags;
            if (!slot->inputFlags)
                ++slot->idleFrames;
            else
                slot->idleFrames = 0;
            ++slot;
        } while (++port < count);
    }
    return ((u32)slots[1].inputFlags << 16) | slots[0].inputFlags;
}
