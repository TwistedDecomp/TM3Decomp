#include "bullet_flight.h"

#define VEHICLE_DATA __attribute__((section(".sdata.vehiclecontact"), aligned(4)))

char vehicleActionFormat[] VEHICLE_DATA = "%s!";
u8 projectionLimitPairs[4][2] VEHICLE_DATA = { {24, 25}, {26, 27}, {20, 21}, {22, 23} };
BulletNamePrefix unknownBulletSource[1] __attribute__((section(".sdata.bulletlabels"), aligned(4))) = { { .text = "UNKNOWN" } };
char bulletWeaponLabel[] __attribute__((section(".sdata.bulletlabels"), aligned(4))) = "BULLET";
