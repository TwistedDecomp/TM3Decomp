#include "effect_position.h"

#define WEAPON_DATA __attribute__((section(".sdata.weaponlabels"), aligned(4)))

char weaponSpecialLabel[] WEAPON_DATA = "SPECIAL";
char weaponDummyLabel[] WEAPON_DATA = "DUMMY";
char weaponDummy2Label[] WEAPON_DATA = "DUMMY2";
char weaponEyeLabel[] WEAPON_DATA = "EYE";
char weaponRadarLabel[] WEAPON_DATA = "RADAR";
char weaponMortarLabel[] WEAPON_DATA = "MORTAR";
char weaponRainLabel[] WEAPON_DATA = "RAIN";
char weaponSpeedLabel[] WEAPON_DATA = "SPEED";
char weaponRemoteLabel[] WEAPON_DATA = "REMOTE";
char weaponNapalmLabel[] WEAPON_DATA = "NAPALM";
char weaponFreezeLabel[] WEAPON_DATA = "FREEZE";
char weaponPowerLabel[] WEAPON_DATA = "POWER";
char weaponHomingLabel[] WEAPON_DATA = "HOMING";
char weaponFireLabel[] WEAPON_DATA = "FIRE";

EffectOffset entityEffectOffset[1] WEAPON_DATA = { { { 0, -700, 0 }, 0 } };
EffectOffset vehicleSpawnEffectOffset WEAPON_DATA = { { 0, -200, 0 }, 0 };
EffectOffset mapStripEffectOffset[1] __attribute__((section(".sdata.mapstrip"), aligned(4))) = { { { 0, -700, 0 }, 0 } };
