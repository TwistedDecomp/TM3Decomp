#include "libcomb.h"
#include "vblank.h"
#include "draw_sync.h"
#include "gpu_environment.h"
#include "link_state.h"

static inline void waitTwoFrames(void) {
    VSync(0);
    VSync(0);
}

/*
 * Link handshake. Wait for the peer, settle which console signals first, swap
 * the link modes and the command word, and repeat until both consoles sent the
 * same command (a zero command accepts anything). Unless the caller skips it,
 * the two consoles then blank and restore their displays in step.
 * Returns 0 when the peer times out.
 */
s32 performLinkHandshake(s32 command, s32 skipDisplaySync) {
    DisplayEnv display;
    u32 start = *linkSession.counter;
    LinkState *link = &linkSession;
    s32 waited, role, previousMode, peerMode, peerCommand;
    s32 active;

    for (;;) {
        waited = 0;
        link->start = start;
        while ((active = link->timeoutCallback()) != 0) {
            if (linkCableDetected())
                break;
            waited = 1;
        }

        if (!active)
            return 0;
        if (waited) {
            do {
                VSync(0);
            } while (*link->counter & 7);
        }
        if (CombCTS()) {
            CombSetRTS(1);
            role = LINK_CLIENT;
        } else {
            CombSetRTS(1);
            link->start = start;
            if (!waited)
                link->start = start + 8;
            while ((active = link->timeoutCallback()) && !CombCTS()) {
                /* Wait until the peer signals or the timeout expires. */
            }
            if (!active) {
                CombSetRTS(0);
                return 0;
            }
            role = LINK_HOST;
        }

        VSync(0);
        CombSetRTS(0);
        previousMode = linkSession.mode;
        linkSession.mode = role;
        if (!transferLinkBlock(&previousMode, 4, &peerMode, 4) ||
            !transferLinkBlock(&command, 4, &peerCommand, 4)) {
            linkSession.mode = previousMode;
            continue;
        }
        if (command == 0 || command == peerCommand)
            break;
    }
    linkSession.mode = linkSession.nextMode[previousMode][peerMode][role];
    if (!skipDisplaySync) {
        DrawSync(0);
        SetDispMask(0);
        GetDispEnv(&display);
        linkSession.start = start + 1;
        if (!waited)
            linkSession.start = start + 9;
        CombSetRTS(1);
        while ((active = linkSession.timeoutCallback()) && !CombCTS()) {
            /* Wait until the peer signals or the timeout expires. */
        }
        if (!active) {
            CombSetRTS(0);
            waitTwoFrames();
            SetDispMask(1);
            waitTwoFrames();
            return 0;
        }
        CombResetVBLANK();
        waitTwoFrames();
        PutDispEnv(&display);
        waitTwoFrames();
        SetDispMask(1);
        waitTwoFrames();
        CombSetRTS(0);
        waitTwoFrames();
    }
    return 1;
}
