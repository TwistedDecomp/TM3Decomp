#ifndef TM3_CONTACT_SURFACE_H
#define TM3_CONTACT_SURFACE_H

#include "common.h"

/* Indexed by terrain material kind. Keep the original BSS symbols. */
#define fixedWheelStaticFriction D_8008A0F8
#define bodyStaticFriction D_8008A120
#define fixedWheelSlidingFriction D_8008A148
#define bodySlidingFriction D_8008A170
#define steeredWheelStaticFriction D_8008A198
#define steeredWheelSlidingFriction D_8008A1C0
#define contactVelocityDrag D_8008A1E8

extern s32 fixedWheelStaticFriction[9];
extern s32 bodyStaticFriction[9];
extern s32 fixedWheelSlidingFriction[9];
extern s32 bodySlidingFriction[9];
extern s32 steeredWheelStaticFriction[9];
extern s32 steeredWheelSlidingFriction[9];
extern s32 contactVelocityDrag[9];

#endif
