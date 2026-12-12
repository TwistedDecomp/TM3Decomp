#include "link_state.h"
#include "libcomb.h"
#include "serial_port.h"

extern s32 read(s32 handle, void *buffer, u32 size);
extern s32 write(s32 handle, void *buffer, u32 size);

#define LINK_PORT ((volatile SerialPort *)0x1F801050)

static inline s32 writeLink(void *data, u32 size) {
    linkSession.start = *linkSession.counter;
    return write(linkSession.writeHandle, data, size);
}

static inline s32 readLink(void *data, u32 size) {
    linkSession.start = *linkSession.counter;
    return read(linkSession.readHandle, data, size);
}

static inline s32 finishLinkTransfer(s32 ok) {
    if (!ok) {
        CombReset();
    }
    CombSetControl(CombControlStatus() & ~1U);
    LINK_PORT->status &= 0xFF7F;
    return ok;
}

#define SEND_BLOCK(data, size, retryLabel) { \
    if ((size) != 0) { \
        checksum = 0x71; \
        for (i = 0; i < (size); ++i) { \
            checksum ^= (data)[i]; \
        } \
        attempt = 0; \
    retryLabel: \
        written = writeLink((data), (size)); \
        ++attempt; \
        checksumWritten = writeLink(&checksum, 1); \
        ackRead = readLink(&acknowledged, 1); \
        if (!(((u32)written == (size) || (u32)written == (size) - 1) && (u32)checksumWritten < 2 && \
              ackRead == 1 && acknowledged) && attempt < 9) { \
            goto retryLabel; \
        } \
        if (attempt >= 9) { \
            return finishLinkTransfer(0); \
        } \
    } \
}

#define RECEIVE_BLOCK(data, size, retryLabel) { \
    if ((size) != 0) { \
        attempt = 0; \
    retryLabel: \
        received = readLink((data), (size)); \
        checksum = 0x71; \
        for (i = 0; i < (size); ++i) { \
            checksum ^= (data)[i]; \
        } \
        checksumRead = readLink(&peerChecksum, 1); \
        if (checksumRead == 1 && peerChecksum == checksum) { \
            acknowledged = 1; \
        } else { \
            acknowledged = 0; \
        } \
        ackWritten = writeLink(&acknowledged, 1); \
        ++attempt; \
        if (!((u32)received == (size) && checksumRead == 1 && (u32)ackWritten < 2 && acknowledged) && \
            attempt < 9) { \
            goto retryLabel; \
        } \
        if (attempt >= 9) { \
            return finishLinkTransfer(0); \
        } \
    } \
}

/*
 * Exchange one checksummed payload block over the PlayStation link cable.
 * Host (mode 2) sends then receives; client (mode 1) receives then sends.
 * The ninth attempt always reports failure, even if its acknowledgement succeeds.
 */
s32 transferLinkBlock(void *send, u32 sendBytes, void *receive, u32 receiveBytes) {
    u8 *sendBuf = send;
    u8 *recvBuf = receive;
    u8 checksum;
    u8 acknowledged;
    u8 peerChecksum;
    u32 i;
    s32 attempt;
    s32 written, checksumWritten, ackRead;
    s32 received, checksumRead, ackWritten;

    if (linkSession.mode == LINK_HOST) {
        SEND_BLOCK(sendBuf, sendBytes, retryHostSend);
        RECEIVE_BLOCK(recvBuf, receiveBytes, retryHostReceive);
    } else if (linkSession.mode == LINK_CLIENT) {
        RECEIVE_BLOCK(recvBuf, receiveBytes, retryClientReceive);
        SEND_BLOCK(sendBuf, sendBytes, retryClientSend);
    }
    return finishLinkTransfer(1);
}
