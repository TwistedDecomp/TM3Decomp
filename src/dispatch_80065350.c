#include "pad_alignment.h"

void sendAtLoadAct(PadPort *port) {
    switch (port->requestState) {
    case 2:
        preparePadModeQuery(port, port->requestIndex);
        break;
    case 3:
        preparePadActuatorQuery(port, port->requestIndex);
        break;
    case 4:
        if (port->requestPart == 0)
            preparePadCombinationQuery(port, port->requestIndex);
        else
            preparePadCommand4B(port);
        break;
    }
}
