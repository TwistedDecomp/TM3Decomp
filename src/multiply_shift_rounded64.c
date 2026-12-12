#include "rounded_multiply.h"
s64 multiplyShiftRounded64(s32 value, s32 scale, u32 shift) {
    register s64 product __asm__("$2");
    register s64 rounding __asm__("$4");
    register u32 count __asm__("$8");
    register s32 half __asm__("$7");
    register s64 result __asm__("$10");
    register u32 range __asm__("$4");
    __asm__ volatile("mult %0,%1" : : "r"(value), "r"(scale) : "hi","lo");
    count = shift - 1;
    half = 1;
    __asm__("sllv %0,%0,%1" : "+r"(half) : "r"(count));
    rounding = half;
    __asm__ volatile("mfhi %M0\n\tmflo %L0" : "=r"(product));
    product += rounding;
    /* Shift the signed high:low pair by the low six count bits. The R3000A
     * masks each variable word shift to five bits; count zero skips the
     * cross-word merge. This also covers counts above 63. */
    __asm__ volatile(
        ".set noreorder\n\t"
        "sll %1,%2,26\n\t"
        "bgez %1,1f\n\tnop\n\t"
        "srav %L0,%M3,%2\n\t"
        "bgez $0,3f\n\tsra %M0,%M3,31\n"
        "1:\n\tbeqz %1,2f\n\tsrlv %L0,%L3,%2\n\t"
        "negu %1,%2\n\tsllv %1,%M3,%1\n\tor %L0,%L0,%1\n"
        "2:\n\tsrav %M0,%M3,%2\n"
        "3:\n\t.set reorder"
        : "=&r"(result), "=&r"(range) : "r"(shift), "r"(product));
    return result;
}
