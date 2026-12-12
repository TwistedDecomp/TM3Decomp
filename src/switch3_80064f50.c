#include "pad_alignment.h"

void _padSendAtLoadInfo(PadPort *port) {
    switch (port->requestState) {
    case 2:
        preparePadModelQuery(port);
        break;
    case 3:
        preparePadModeQuery(port, port->currentMode);
        break;
    case 4:
        preparePadCombinationQuery(port, port->requestIndex);
        break;
    }
}
