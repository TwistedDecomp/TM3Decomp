#ifndef TM3_GTE_MACROS_H
#define TM3_GTE_MACROS_H

/*
 * Standard PlayStation 1 GTE (COP2) hardware intrinsic macros (Sony PsyQ
 * gtemac.h / inline_c.h equivalents).
 *
 * Macros in this header expand to COP2/GTE instructions (lwc2, swc2, mtc2,
 * mfc2, ctc2, cfc2, cop2), with one exception: gte_SetRotTransMatrix pairs
 * CPU lw instructions into compiler-allocated scratch registers with ctc2
 * loads (PS1 R3000 has no lwc2 for COP2 control registers). There are no
 * register pins and no scheduler barriers. Functions using this header are
 * verified under stock PsyQ + ASPSX 2.77 in docs/reference_audit.csv under
 * the separate 'exact; C + GTE intrinsics (not assembly-free)' tier.
 */

/* --- Vector / data register loads (lwc2 / mtc2) --- */

#define gte_ldv0(r0) \
    __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(r0))

#define gte_ldv0_m(r0) \
    __asm__ volatile("lwc2 $0, %0\n\tlwc2 $1, %1" \
                     : : "m"(((const volatile u32 *)(r0))[0]), \
                         "m"(((const volatile u32 *)(r0))[1]))

#define gte_ldv1(r0) \
    __asm__ volatile("lwc2 $2, 0(%0)\n\tlwc2 $3, 4(%0)" : : "r"(r0))

#define gte_ldv2(r0) \
    __asm__ volatile("lwc2 $4, 0(%0)\n\tlwc2 $5, 4(%0)" : : "r"(r0))

#define gte_ldv3(r0, r1, r2) \
    do {                     \
        gte_ldv0(r0);        \
        gte_ldv1(r1);        \
        gte_ldv2(r2);        \
    } while (0)

#define gte_ldv2_contiguous(r0) \
    __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)\n\tlwc2 $2, 8(%0)\n\tlwc2 $3, 12(%0)" : : "r"(r0))

#define gte_ldv3_contiguous(r0) \
    __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)\n\tlwc2 $2, 8(%0)\n\tlwc2 $3, 12(%0)\n\tlwc2 $4, 16(%0)\n\tlwc2 $5, 20(%0)" : : "r"(r0))

#define gte_ldv3_pairs(r0)                                                   \
    do {                                                                     \
        __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(r0));    \
        __asm__ volatile("lwc2 $2, 8(%0)\n\tlwc2 $3, 12(%0)" : : "r"(r0));   \
        __asm__ volatile("lwc2 $4, 16(%0)\n\tlwc2 $5, 20(%0)" : : "r"(r0));  \
    } while (0)

#define gte_ldv3_six(r0)                                        \
    do {                                                        \
        __asm__ volatile("lwc2 $0, 0(%0)" : : "r"(r0));         \
        __asm__ volatile("lwc2 $1, 4(%0)" : : "r"(r0));         \
        __asm__ volatile("lwc2 $2, 8(%0)" : : "r"(r0));         \
        __asm__ volatile("lwc2 $3, 12(%0)" : : "r"(r0));        \
        __asm__ volatile("lwc2 $4, 16(%0)" : : "r"(r0));        \
        __asm__ volatile("lwc2 $5, 20(%0)" : : "r"(r0));        \
    } while (0)

#define gte_ldv3_six_m(r0)                                                          \
    {                                                                               \
        __asm__ volatile("lwc2 $0, %0" : : "m"(((const volatile u32 *)(r0))[0]));   \
        __asm__ volatile("lwc2 $1, %0" : : "m"(((const volatile u32 *)(r0))[1]));   \
        __asm__ volatile("lwc2 $2, %0" : : "m"(((const volatile u32 *)(r0))[2]));   \
        __asm__ volatile("lwc2 $3, %0" : : "m"(((const volatile u32 *)(r0))[3]));   \
        __asm__ volatile("lwc2 $4, %0" : : "m"(((const volatile u32 *)(r0))[4]));   \
        __asm__ volatile("lwc2 $5, %0" : : "m"(((const volatile u32 *)(r0))[5]));   \
    }

#define gte_ldvxy0(r0) __asm__ volatile("mtc2 %0, $0" : : "r"(r0))
#define gte_ldvz0(r0)  __asm__ volatile("mtc2 %0, $1" : : "r"(r0))
#define gte_ldvxy1(r0) __asm__ volatile("mtc2 %0, $2" : : "r"(r0))
#define gte_ldvz1(r0)  __asm__ volatile("mtc2 %0, $3" : : "r"(r0))
#define gte_ldvxy2(r0) __asm__ volatile("mtc2 %0, $4" : : "r"(r0))
#define gte_ldvz2(r0)  __asm__ volatile("mtc2 %0, $5" : : "r"(r0))

#define gte_ldrgb(r0) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(r0))
#define gte_ldrgb3(r0, r1, r2) \
    do {                                                     \
        __asm__ volatile("lwc2 $20, 0(%0)" : : "r"(r0));     \
        __asm__ volatile("lwc2 $21, 0(%0)" : : "r"(r1));     \
        __asm__ volatile("lwc2 $22, 0(%0)" : : "r"(r2));     \
    } while (0)

#define gte_lddp(r0)  __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define gte_ldir0(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define gte_ldir1(r0) __asm__ volatile("mtc2 %0, $9" : : "r"(r0))
#define gte_ldir2(r0) __asm__ volatile("mtc2 %0, $10" : : "r"(r0))
#define gte_ldir3(r0) __asm__ volatile("mtc2 %0, $11" : : "r"(r0))

#define gte_ldsv(r0)                                         \
    do {                                                     \
        __asm__ volatile("mtc2 %0, $9" : : "r"((r0)->vx));   \
        __asm__ volatile("mtc2 %0, $10" : : "r"((r0)->vy));  \
        __asm__ volatile("mtc2 %0, $11" : : "r"((r0)->vz));  \
    } while (0)

#define gte_ldsv_xyz(x, y, z)                                \
    do {                                                     \
        __asm__ volatile("mtc2 %0, $9" : : "r"(x));          \
        __asm__ volatile("mtc2 %0, $10" : : "r"(y));         \
        __asm__ volatile("mtc2 %0, $11" : : "r"(z));         \
    } while (0)

#define gte_ldopv1(r0) \
    __asm__ volatile("lwc2 $9, 0(%0)\n\tlwc2 $10, 4(%0)\n\tlwc2 $11, 8(%0)" : : "r"(r0))

#define gte_ldopv2(r0) \
    __asm__ volatile("lwc2 $9, 0(%0)\n\tlwc2 $10, 4(%0)\n\tlwc2 $11, 8(%0)" : : "r"(r0))

#define gte_ldlvl(r0) \
    __asm__ volatile("lwc2 $9, 0(%0)\n\tlwc2 $10, 4(%0)\n\tlwc2 $11, 8(%0)" : : "r"(r0))

#define gte_ldlvnl(r0) \
    __asm__ volatile("lwc2 $25, 0(%0)\n\tlwc2 $26, 4(%0)\n\tlwc2 $27, 8(%0)" : : "r"(r0))

#define gte_ldmac0(r0) __asm__ volatile("mtc2 %0, $24" : : "r"(r0))
#define gte_ldmac1(r0) __asm__ volatile("mtc2 %0, $25" : : "r"(r0))
#define gte_ldmac2(r0) __asm__ volatile("mtc2 %0, $26" : : "r"(r0))
#define gte_ldmac3(r0) __asm__ volatile("mtc2 %0, $27" : : "r"(r0))
#define gte_ldlzcs(r0) __asm__ volatile("mtc2 %0, $30" : : "r"(r0))

#define gte_ldsxy0(r0) __asm__ volatile("mtc2 %0, $12" : : "r"(r0))
#define gte_ldsxy1(r0) __asm__ volatile("mtc2 %0, $13" : : "r"(r0))
#define gte_ldsxy2(r0) __asm__ volatile("mtc2 %0, $14" : : "r"(r0))
#define gte_ldsxy3(r0, r1, r2)                               \
    do {                                                     \
        __asm__ volatile("mtc2 %0, $12" : : "r"(r0));        \
        __asm__ volatile("mtc2 %0, $13" : : "r"(r1));        \
        __asm__ volatile("mtc2 %0, $14" : : "r"(r2));        \
    } while (0)

#define gte_ldsxy0_p(r0) __asm__ volatile("lwc2 $12, 0(%0)" : : "r"(r0))
#define gte_ldsxy1_p(r0) __asm__ volatile("lwc2 $13, 0(%0)" : : "r"(r0))
#define gte_ldsxy2_p(r0) __asm__ volatile("lwc2 $14, 0(%0)" : : "r"(r0))
#define gte_ldsxy3_p(r0, r1, r2)                             \
    do {                                                     \
        __asm__ volatile("lwc2 $12, 0(%0)" : : "r"(r0));     \
        __asm__ volatile("lwc2 $13, 0(%0)" : : "r"(r1));     \
        __asm__ volatile("lwc2 $14, 0(%0)" : : "r"(r2));     \
    } while (0)

#define gte_ldsxy3_p_grouped(r0, r1, r2) \
    __asm__ volatile("lwc2 $12, 0(%0)\n\tlwc2 $13, 0(%1)\n\tlwc2 $14, 0(%2)" : : "r"(r0), "r"(r1), "r"(r2))

#define gte_ldsz3(r0, r1, r2)                                \
    do {                                                     \
        __asm__ volatile("mtc2 %0, $17" : : "r"(r0));        \
        __asm__ volatile("mtc2 %0, $18" : : "r"(r1));        \
        __asm__ volatile("mtc2 %0, $19" : : "r"(r2));        \
    } while (0)

#define gte_ldsz4(r0, r1, r2, r3)                            \
    do {                                                     \
        __asm__ volatile("mtc2 %0, $16" : : "r"(r0));        \
        __asm__ volatile("mtc2 %0, $17" : : "r"(r1));        \
        __asm__ volatile("mtc2 %0, $18" : : "r"(r2));        \
        __asm__ volatile("mtc2 %0, $19" : : "r"(r3));        \
    } while (0)

/* --- Control register / matrix loads (ctc2) --- */

#define gte_ldR11R12(r0) __asm__ volatile("ctc2 %0, $0" : : "r"(r0))
#define gte_ldR13R21(r0) __asm__ volatile("ctc2 %0, $1" : : "r"(r0))
#define gte_ldR22R23(r0) __asm__ volatile("ctc2 %0, $2" : : "r"(r0))

/*
 * PS1 R3000 MIPS has no lwc2 instruction for COP2 control registers ($0..$31);
 * loading a GTE matrix (rotation + translation, light, or color) from memory
 * requires lw into compiler-allocated scratch registers followed immediately
 * by ctc2 (identical in function to Sony's PsyQ inline_c.h gte_SetRotMatrix /
 * gte_SetTransMatrix). Both match_integrity.py and audit_reference.py permit
 * lw inside a GTE macro block ONLY when every loaded register is consumed by
 * ctc2 in the same block (no hardcoded register pins, no nop, no stores).
 */
#define gte_SetRotTransMatrix(m)                                              \
    do {                                                                      \
        u32 _a, _b, _c, _d;                                                   \
        __asm__ volatile(                                                     \
            "lw %0, 0(%4)\n\tlw %1, 4(%4)\n\tlw %2, 8(%4)\n\tlw %3, 12(%4)\n\tctc2 %0, $0\n\tctc2 %1, $1\n\tctc2 %2, $2\n\tctc2 %3, $3" \
            : "=&r"(_a), "=&r"(_b), "=&r"(_c), "=&r"(_d)                      \
            : "r"(m));                                                        \
        __asm__ volatile(                                                     \
            "lw %0, 16(%4)\n\tlw %1, 20(%4)\n\tlw %2, 24(%4)\n\tlw %3, 28(%4)\n\tctc2 %0, $4\n\tctc2 %1, $5\n\tctc2 %2, $6\n\tctc2 %3, $7" \
            : "=&r"(_a), "=&r"(_b), "=&r"(_c), "=&r"(_d)                      \
            : "r"(m));                                                        \
    } while (0)
#define gte_ldR31R32(r0) __asm__ volatile("ctc2 %0, $3" : : "r"(r0))
#define gte_ldR33(r0)    __asm__ volatile("ctc2 %0, $4" : : "r"(r0))
#define gte_ldTRX(r0)    __asm__ volatile("ctc2 %0, $5" : : "r"(r0))
#define gte_ldTRY(r0)    __asm__ volatile("ctc2 %0, $6" : : "r"(r0))
#define gte_ldTRZ(r0)    __asm__ volatile("ctc2 %0, $7" : : "r"(r0))

#define gte_ldRot0123(r0, r1, r2, r3) \
    __asm__ volatile("ctc2 %0, $0\n\tctc2 %1, $1\n\tctc2 %2, $2\n\tctc2 %3, $3" : : "r"(r0), "r"(r1), "r"(r2), "r"(r3))

#define gte_ldRot5(r0, r1, r2, r3, r4) \
    __asm__ volatile("ctc2 %0, $0\n\tctc2 %1, $1\n\tctc2 %2, $2\n\tctc2 %3, $3\n\tctc2 %4, $4" \
                     : : "r"(r0), "r"(r1), "r"(r2), "r"(r3), "r"(r4))

#define gte_ldRot33Trans(r0, r1, r2, r3) \
    __asm__ volatile("ctc2 %0, $4\n\tctc2 %1, $5\n\tctc2 %2, $6\n\tctc2 %3, $7" : : "r"(r0), "r"(r1), "r"(r2), "r"(r3))

#define gte_ldtr(rx, ry, rz)                                 \
    do {                                                     \
        __asm__ volatile("ctc2 %0, $5" : : "r"(rx));         \
        __asm__ volatile("ctc2 %0, $6" : : "r"(ry));         \
        __asm__ volatile("ctc2 %0, $7" : : "r"(rz));         \
    } while (0)

#define gte_SetRotMatrix(m)                                  \
    do {                                                     \
        const u32 *_rm = (const u32 *)(m);                   \
        __asm__ volatile("ctc2 %0, $0" : : "r"(_rm[0]));     \
        __asm__ volatile("ctc2 %0, $1" : : "r"(_rm[1]));     \
        __asm__ volatile("ctc2 %0, $2" : : "r"(_rm[2]));     \
        __asm__ volatile("ctc2 %0, $3" : : "r"(_rm[3]));     \
        __asm__ volatile("ctc2 %0, $4" : : "r"(((const s16 *)(m))[8])); \
    } while (0)

#define gte_SetTransMatrix(m)                                \
    do {                                                     \
        const s32 *_tm = (const s32 *)((const u8 *)(m) + 20);\
        __asm__ volatile("ctc2 %0, $5" : : "r"(_tm[0]));     \
        __asm__ volatile("ctc2 %0, $6" : : "r"(_tm[1]));     \
        __asm__ volatile("ctc2 %0, $7" : : "r"(_tm[2]));     \
    } while (0)

#define gte_SetGeomOffset(ofx, ofy)                          \
    do {                                                     \
        __asm__ volatile("ctc2 %0, $24" : : "r"((ofx) << 16)); \
        __asm__ volatile("ctc2 %0, $25" : : "r"((ofy) << 16)); \
    } while (0)

#define gte_SetGeomScreen(h) __asm__ volatile("ctc2 %0, $26" : : "r"(h))
#define gte_SetDQA(dqa)      __asm__ volatile("ctc2 %0, $27" : : "r"(dqa))
#define gte_SetDQB(dqb)      __asm__ volatile("ctc2 %0, $28" : : "r"(dqb))
#define gte_SetZSF3(zsf3)    __asm__ volatile("ctc2 %0, $29" : : "r"(zsf3))
#define gte_SetZSF4(zsf4)    __asm__ volatile("ctc2 %0, $30" : : "r"(zsf4))

/* --- Data & control register stores (swc2 / mfc2 / cfc2) --- */

#define gte_stsxy(r0)  __asm__ volatile("swc2 $14, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsxy0(r0) __asm__ volatile("swc2 $12, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsxy1(r0) __asm__ volatile("swc2 $13, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsxy2(r0) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(r0) : "memory")

#define gte_stsxy3(r0, r1, r2)                                       \
    do {                                                             \
        __asm__ volatile("swc2 $12, 0(%0)" : : "r"(r0) : "memory");  \
        __asm__ volatile("swc2 $13, 0(%0)" : : "r"(r1) : "memory");  \
        __asm__ volatile("swc2 $14, 0(%0)" : : "r"(r2) : "memory");  \
    } while (0)

#define gte_stsxy3_contiguous(r0) \
    __asm__ volatile("swc2 $12, 0(%0)\n\tswc2 $13, 4(%0)\n\tswc2 $14, 8(%0)" : : "r"(r0) : "memory")

#define gte_stsxy3_f(r0) \
    __asm__ volatile("swc2 $12, 8(%0)\n\tswc2 $13, 12(%0)\n\tswc2 $14, 16(%0)" : : "r"(r0) : "memory")

#define gte_stsxy3_ft(r0) \
    __asm__ volatile("swc2 $12, 8(%0)\n\tswc2 $13, 16(%0)\n\tswc2 $14, 24(%0)" : : "r"(r0) : "memory")

#define gte_stsxy3_gt(r0) \
    __asm__ volatile("swc2 $12, 8(%0)\n\tswc2 $13, 20(%0)\n\tswc2 $14, 32(%0)" : : "r"(r0) : "memory")

#define gte_stsz1_p(r0) __asm__ volatile("swc2 $17, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsz3_p(r0) __asm__ volatile("swc2 $19, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsz3_contiguous(r0) \
    __asm__ volatile("swc2 $17, 0(%0)\n\tswc2 $18, 4(%0)\n\tswc2 $19, 8(%0)" : : "r"(r0) : "memory")
#define gte_stopz_p(r0) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(r0) : "memory")

#define gte_stsz(r0)    __asm__ volatile("mfc2 %0, $19" : "=r"(r0))
#define gte_stsz0(r0)   __asm__ volatile("mfc2 %0, $16" : "=r"(r0))
#define gte_stsz1(r0)   __asm__ volatile("mfc2 %0, $17" : "=r"(r0))
#define gte_stsz2(r0)   __asm__ volatile("mfc2 %0, $18" : "=r"(r0))
#define gte_stsz3(r0)   __asm__ volatile("mfc2 %0, $19" : "=r"(r0))
#define gte_stszotz(r0) __asm__ volatile("mfc2 %0, $19" : "=r"(r0))
#define gte_stotz(r0)   __asm__ volatile("mfc2 %0, $7" : "=r"(r0))
#define gte_stopz(r0)   __asm__ volatile("mfc2 %0, $24" : "=r"(r0))
#define gte_stflg(r0)   __asm__ volatile("cfc2 %0, $31" : "=r"(r0))
#define gte_stlzcr(r0)  __asm__ volatile("mfc2 %0, $31" : "=r"(r0))

#define gte_stmac0(r0)  __asm__ volatile("mfc2 %0, $24" : "=r"(r0))
#define gte_stmac1(r0)  __asm__ volatile("mfc2 %0, $25" : "=r"(r0))
#define gte_stmac2(r0)  __asm__ volatile("mfc2 %0, $26" : "=r"(r0))
#define gte_stmac3(r0)  __asm__ volatile("mfc2 %0, $27" : "=r"(r0))

#define gte_stir0(r0)   __asm__ volatile("mfc2 %0, $8" : "=r"(r0))
#define gte_stir1(r0)   __asm__ volatile("mfc2 %0, $9" : "=r"(r0))
#define gte_stir2(r0)   __asm__ volatile("mfc2 %0, $10" : "=r"(r0))
#define gte_stir3(r0)   __asm__ volatile("mfc2 %0, $11" : "=r"(r0))

#define gte_stlvnl(r0) \
    __asm__ volatile("swc2 $25, 0(%0)\n\tswc2 $26, 4(%0)\n\tswc2 $27, 8(%0)" : : "r"(r0) : "memory")

#define gte_stlvnl0(r0) __asm__ volatile("mfc2 %0, $25" : "=r"(r0))
#define gte_stlvnl1(r0) __asm__ volatile("mfc2 %0, $26" : "=r"(r0))
#define gte_stlvnl2(r0) __asm__ volatile("mfc2 %0, $27" : "=r"(r0))

#define gte_stsv(r0)                                         \
    do {                                                     \
        s32 _x, _y, _z;                                      \
        __asm__ volatile("mfc2 %0, $9" : "=r"(_x));          \
        __asm__ volatile("mfc2 %0, $10" : "=r"(_y));         \
        __asm__ volatile("mfc2 %0, $11" : "=r"(_z));         \
        (r0)->vx = _x;                                       \
        (r0)->vy = _y;                                       \
        (r0)->vz = _z;                                       \
    } while (0)

#define gte_strgb(r0) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(r0) : "memory")

#define gte_strgb3(r0, r1, r2)                                       \
    do {                                                             \
        __asm__ volatile("swc2 $20, 0(%0)" : : "r"(r0) : "memory");  \
        __asm__ volatile("swc2 $21, 0(%0)" : : "r"(r1) : "memory");  \
        __asm__ volatile("swc2 $22, 0(%0)" : : "r"(r2) : "memory");  \
    } while (0)

/* --- GTE commands (cop2) --- */

#define gte_rtps()         __asm__ volatile("cop2 0x0180001")
#define gte_rtpt()         __asm__ volatile("cop2 0x0280030")
#define gte_nclip()        __asm__ volatile("cop2 0x1400006")
#define gte_avsz3()        __asm__ volatile("cop2 0x158002d")
#define gte_avsz4()        __asm__ volatile("cop2 0x168002e")

#define gte_rtv0()         __asm__ volatile("cop2 0x0486012")
#define gte_rtv1()         __asm__ volatile("cop2 0x048e012")
#define gte_rtv2()         __asm__ volatile("cop2 0x0496012")
#define gte_rtir()         __asm__ volatile("cop2 0x049e012")
#define gte_rtv0tr()       __asm__ volatile("cop2 0x0480012")
#define gte_rtv1tr()       __asm__ volatile("cop2 0x0488012")
#define gte_rtv2tr()       __asm__ volatile("cop2 0x0490012")
#define gte_rtirtr()       __asm__ volatile("cop2 0x0498012")
#define gte_rtv0_noshift() __asm__ volatile("cop2 0x0406012")

#define gte_llv0()         __asm__ volatile("cop2 0x04a6012")
#define gte_lcv0()         __asm__ volatile("cop2 0x04c6012")
#define gte_llir()         __asm__ volatile("cop2 0x04be012")
#define gte_lcir()         __asm__ volatile("cop2 0x04de012")

#define gte_sqr0()         __asm__ volatile("cop2 0x0a00428")
#define gte_sqr12()        __asm__ volatile("cop2 0x0a80428")
#define gte_op0()          __asm__ volatile("cop2 0x170000c")
#define gte_op12()         __asm__ volatile("cop2 0x178000c")
#define gte_gpf0()         __asm__ volatile("cop2 0x190003d")
#define gte_gpf12()        __asm__ volatile("cop2 0x198003d")
#define gte_gpl0()         __asm__ volatile("cop2 0x1a0003e")
#define gte_gpl12()        __asm__ volatile("cop2 0x1a8003e")

#define gte_ncs()          __asm__ volatile("cop2 0x0c8041e")
#define gte_nct()          __asm__ volatile("cop2 0x0d80420")
#define gte_ncds()         __asm__ volatile("cop2 0x0e80413")
#define gte_ncdt()         __asm__ volatile("cop2 0x0f80416")
#define gte_nccs()         __asm__ volatile("cop2 0x108041b")
#define gte_ncct()         __asm__ volatile("cop2 0x118043f")
#define gte_cdp()          __asm__ volatile("cop2 0x1280414")
#define gte_cc()           __asm__ volatile("cop2 0x138041c")
#define gte_dpcl()         __asm__ volatile("cop2 0x0680029")
#define gte_dpcs()         __asm__ volatile("cop2 0x0780010")
#define gte_dpct()         __asm__ volatile("cop2 0x0f8002a")
#define gte_intpl()        __asm__ volatile("cop2 0x0980011")

#endif
