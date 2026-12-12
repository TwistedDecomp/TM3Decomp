#include "transform_basis.h"

/* Preserve the word alignment of the literal pools interleaved with switch tables. */
#define POOL(group) __attribute__((section(".rodata." #group), aligned(4)))

const char invisibilityActionName[16] POOL(vehicle) = "INVISIBILITY";
const char rearAttackActionName[12] POOL(vehicle) = "REAR ATTACK";
const char drillKillFormat[24] POOL(vehicle) = "KILLED BY %s'S DRILL";
const char vehicleFallDeathText[16] POOL(vehicle) = "FELL TO DEATH";
const char meltedDeathText[16] POOL(vehicle) = "MELTED TO DEATH";
const char emptyInventoryText[16] POOL(vehicle) = "EMPTY INVENTORY";
const char weaponDoesNotFireText[20] POOL(vehicle) = "WEAPON DOESN'T FIRE";
const char noneInInventoryText[20] POOL(vehicle) = "NONE IN INVENTORY";
const char burnedDeathText[16] POOL(vehicle) = "BURNED TO DEATH";
const char noTurboEnergyText[24] POOL(vehicle) = "NO TURBO ENERGY LEFT";
const char specialEnergyFormat[28] POOL(vehicle) = "NOT ENOUGH ENERGY FOR %s";

const char noGroundedWheelsText[24] POOL(wheels) = "NO WHEELS ON THE GROUND";
const char oneGroundedWheelText[28] POOL(wheels) = "ONLY 1 WHEEL ON THE GROUND";
const char groundedWheelsFormat[32] POOL(wheels) = "ONLY %d WHEELS ON THE GROUND";
const char turboDepletedText[24] POOL(wheels) = "RAN OUT OF TURBO ENERGY";

const char lungeKillFormat[24] POOL(contact) = "KILLED BY %s'S LUNGE";
const char ramKillFormat[24] POOL(contact) = "RAMMED TO DEATH BY %s";
const char contactFallDeathText[16] POOL(contact) = "FELL TO DEATH";

const char projectilePlayerFormat[12] POOL(projectile) = "PLAYER %d";
const char bulletKillFormat[20] POOL(projectile) = "KILLED BY %s'S %s";
const char lightningName[12] POOL(projectile) = "LIGHTNING";
const char spaceshipName[12] POOL(projectile) = "SPACESHIP";
const char energyBeamName[12] POOL(projectile) = "ENERGY BEAM";
const char rainMissileName[16] POOL(projectile) = "RAIN MISSILE";
const char speedMissileName[16] POOL(projectile) = "SPEED MISSILE";
const char ricochetName[12] POOL(projectile) = "RICOCHET";
const char remoteBombName[12] POOL(projectile) = "REMOTE BOMB";
const char freezeMissileName[16] POOL(projectile) = "FREEZE MISSILE";
const char powerMissileName[16] POOL(projectile) = "POWER MISSILE";
const char homingMissileName[16] POOL(projectile) = "HOMING MISSILE";
const char fireMissileName[16] POOL(projectile) = "FIRE MISSILE";
const char ricochetKillFormat[20] POOL(projectile) = "KILLED BY %s'S %s";
const TransformVector ricochetImpactScale[1] POOL(projectile) = { { 8192, 8192, 8192 } };

const char waitingForText[12] POOL(link) = "WAITING FOR";
const char otherConsoleText[16] POOL(link) = "OTHER CONSOLE";
const char otherConsolePausedText[24] POOL(link) = "OTHER CONSOLE PAUSED";
