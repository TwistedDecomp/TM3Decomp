#include "bullet_flight.h"

typedef char *va_list;
#define va_start(ap, last) ((ap) = (va_list)&(last) + ((sizeof(last) + 3) & ~3))

s32 initializeBulletFlightArgs(BulletFlight *shot, ...) {
    va_list ap;
    va_start(ap, shot);
    return initializeBullet(shot, ap);
}
