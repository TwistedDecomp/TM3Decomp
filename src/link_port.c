#include "libcomb.h"
#include "link_state.h"

s32 linkPortOpen = 0;
extern char serialDevicePath[];

extern s32 open(char *path, s32 flags);
extern s32 close(s32 handle);
extern void SwEnterCriticalSection(void);
extern void SwExitCriticalSection(void);

void closeLinkPort(void) {
    LinkState *link = &linkSession;
    link->mode = LINK_OFFLINE;
    if (linkPortOpen != 0) {
        linkPortOpen = 0;
        close(link->writeHandle);
        close(linkSession.readHandle);
        SwEnterCriticalSection();
        DelCOMB();
        SwExitCriticalSection();
    }
}

void openLinkPort(void) {
    LinkState *setup = &linkSession;

    setup->mode = LINK_OFFLINE;
    configureLinkWait(LINK_WAIT_VBLANK, 8);
    if (linkPortOpen != 0) {
        return;
    }
    linkPortOpen = 1;
    AddCOMB();
    CombSetBPS(0x1FA400);
    CombSetPacketSize(4);
    setup->writeHandle = open(serialDevicePath, 2);
    setup->readHandle = open(serialDevicePath, 1);
    setup->nextMode[LINK_OFFLINE][LINK_OFFLINE][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_OFFLINE][LINK_OFFLINE][LINK_CLIENT] = LINK_CLIENT;
    setup->nextMode[LINK_OFFLINE][LINK_HOST][LINK_HOST] = LINK_CLIENT;
    setup->nextMode[LINK_OFFLINE][LINK_HOST][LINK_CLIENT] = LINK_CLIENT;
    setup->nextMode[LINK_OFFLINE][LINK_CLIENT][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_OFFLINE][LINK_CLIENT][LINK_CLIENT] = LINK_HOST;
    setup->nextMode[LINK_HOST][LINK_OFFLINE][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_HOST][LINK_OFFLINE][LINK_CLIENT] = LINK_HOST;
    setup->nextMode[LINK_HOST][LINK_HOST][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_HOST][LINK_HOST][LINK_CLIENT] = LINK_CLIENT;
    setup->nextMode[LINK_HOST][LINK_CLIENT][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_HOST][LINK_CLIENT][LINK_CLIENT] = LINK_HOST;
    setup->nextMode[LINK_CLIENT][LINK_OFFLINE][LINK_HOST] = LINK_CLIENT;
    setup->nextMode[LINK_CLIENT][LINK_OFFLINE][LINK_CLIENT] = LINK_CLIENT;
    setup->nextMode[LINK_CLIENT][LINK_HOST][LINK_HOST] = LINK_CLIENT;
    setup->nextMode[LINK_CLIENT][LINK_HOST][LINK_CLIENT] = LINK_CLIENT;
    setup->nextMode[LINK_CLIENT][LINK_CLIENT][LINK_HOST] = LINK_HOST;
    setup->nextMode[LINK_CLIENT][LINK_CLIENT][LINK_CLIENT] = LINK_CLIENT;
}
