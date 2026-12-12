#include "rounded_multiply.h"

s32 multiplyShiftRounded(s32 value, s32 scale, u32 shift) {
    register u32 highShift __asm__("$4");
    register u32 lowShift __asm__("$5");
    register u32 low __asm__("$2");
    register u32 high __asm__("$3");
    u32 roundBit;

    /* The product stays in HI:LO while the CPU prepares both shift counts. */
    __asm__ volatile("mult %0,%1" : : "r"(value), "r"(scale) : "hi", "lo");
    lowShift = shift - 1;
    highShift = 32 - shift;
    __asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high));
    /* These variable shifts use the low five count bits even when shift is zero. */
    __asm__("srlv %0,%0,%1" : "=r"(low) : "r"(lowShift), "0"(low));
    roundBit = low & 1;
    low >>= 1;
    __asm__("sllv %0,%0,%1" : "=r"(high) : "r"(highShift), "0"(high));
    return (low | high) + roundBit;
}
