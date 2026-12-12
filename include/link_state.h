#ifndef TM3_LINK_STATE_H
#define TM3_LINK_STATE_H

#include "common.h"

typedef s32 (*LinkCallback)(void);

typedef struct {
    s32 readHandle;
    s32 writeHandle;
    LinkCallback timeoutCallback;
    volatile s32 *counter;
    s32 start;
    s32 timeout;
    s32 mode;
    /* Local previous role, peer previous role, role elected by CTS/RTS. */
    s32 nextMode[3][3][3];
} LinkState;

extern LinkState linkSession;

enum { LINK_OFFLINE, LINK_CLIENT, LINK_HOST };
enum { LINK_JOIN_MENU = 0x45, LINK_START_BATTLE_MENU = 0x47 };

s32 linkCableDetected(void);
s32 getLinkRole(void);
s32 performLinkHandshake(s32 command, s32 skipDisplaySync);
s32 transferLinkBlock(void *send, u32 sendBytes, void *receive, u32 receiveBytes);

s32 linkWaitWithinTimeout(void);
enum { LINK_WAIT_VBLANK, LINK_WAIT_COUNTER, LINK_WAIT_CALLBACK };
void openLinkPort(void);
void closeLinkPort(void);
s32 configureLinkWait(s32 mode, ...);
s32 setLinkRole(s32 mode);

#endif
