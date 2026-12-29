#ifndef GTE_H
#define GTE_H

#include "common.h"

/* The only GTE (COP2) header game code includes (docs/PLAN.md section 2.6; docs/pc-port/gte.md, "GTE"). Own macros over the
 * instruction level, named after the mnemonics of include/gte_macros.inc and psx-spx's register names; none of Sony's
 * libgte / inline_c.h / gtemac.h is used or copied (docs/legal.md).
 *
 * Register numbers `n` are the instruction operands, constants 0..31: gte_mtc2 / gte_mfc2 / gte_lwc2 / gte_swc2 take a
 * data register (cop2r0..31), gte_ctc2 / gte_cfc2 a control register (cop2r32..63 are control registers 0..31).
 *
 *   gte_mtc2(n, value)          MTC2: write data register n
 *   gte_mfc2(n)                 MFC2: the u32 value of data register n (an expression), followed by a nop (below)
 *   gte_ctc2(n, value)          CTC2: write control register n
 *   gte_cfc2(n)                 CFC2: the u32 value of control register n (an expression), followed by a nop (below)
 *   gte_mfc2_nd(n), gte_cfc2_nd(n)  the same without the nop
 *   gte_lwc2(n, ptr, off)       LWC2: load data register n from the word at (u8 *)ptr + off (off a constant)
 *   gte_lwc2_m(n, ptr, off)     the same LWC2 without gte_lwc2's memory clobber: the loaded word is the asm's "m" input, so cc1 still
 *                               orders it after a store to that word, but may keep other memory values in registers across it (the
 *                               original's loads do; a function that matches only so uses it)
 *   gte_swc2(n, ptr, off)       SWC2: store data register n to the word at (u8 *)ptr + off
 *   gte_ctc2_rt(ptr)            CTC2 of control registers 0..4 (the rotation matrix) from the five words at ptr, in the fixed
 *                               sequence of the original's inline loads (temporaries $12..$14: lw, lw, ctc2, ctc2, lw, lw, lw, ctc2 x3)
 *   gte_ctc2_tr(ptr)            CTC2 of control registers 5..7 (the translation) from the words at ptr + 20, + 24, + 28 (so one
 *                               ptr, the start of a rotation matrix and its translation, serves both)
 *   gte_ctc2_tv(ptr)            CTC2 of control registers 5..7 (the translation) from the three words at ptr (a vector of its own), in
 *                               the original's order: three loads into $12..$14, then the three ctc2
 *   gte_mtc2_ircol(ptr)         MTC2 of IR1..IR3 (data registers 9..11) from the halfwords at ptr, + 6, + 12 (one column of a
 *                               3x3 matrix of halfwords), in the original's sequence: three lhu into $12..$14, then the three mtc2
 *   gte_mfc2_ircol(ptr)         the reverse: MFC2 of IR1..IR3 into $12..$14, then the three halfword stores at ptr, + 6, + 12
 *   gte_mfc2_sz3q(ptr)          the word at ptr (an `s32 *`) = SZ3 >> 2 (arithmetic), through $12: mfc2, nop, sra, sw
 *   gte_swc2_mac(ptr)           SWC2 of MAC1..MAC3 (data registers 25..27) to the words at ptr, + 4, + 8 in one statement (one address
 *                               register for the three stores: unlike three gte_swc2, cc1 does not hoist the address out of a loop)
 *   gte_ldv0(ptr)               LWC2 of V0 (data registers 0, 1) from the words at ptr, + 4 in one statement with no memory clobber, as
 *                               the original's: cc1 keeps a value loaded before it (an object address read from a table) for after it,
 *                               where gte_lwc2 makes it read the value again. A store to *ptr just before it must not be pending in C
 *   gte_ldv3(ptr)               LWC2 of V0..V2 (data registers 0..5) from the six words at ptr (three SVECTORs in a row) in one
 *                               statement: one address register for the six loads, where six gte_lwc2 on a stack array make cc1
 *                               take the address again
 *   gte_mtc2_sxy3(x0, x1, x2)   MTC2 of SXY0..SXY2 (data registers 12..14) from three values in one statement, written in the original's
 *                               order 12, 14, 13: the three values are in registers before the first move (cc1 loads them together)
 *   gte_mtc2_sz3(z1, z2, z3)    the same for SZ1..SZ3 (data registers 17..19), in order
 *   gte_mtc2_sz4(z0, z1, z2, z3) the same for SZ0..SZ3 (data registers 16..19), in order
 *   gte_swc2_sz4(p0, p1, p2, p3) SWC2 of SZ0..SZ3 (data registers 16..19) to four addresses in one statement, as the original's
 *                               (main Model_draw_entry_mode0, Model_draw_entry_mode1, Model_draw_entry_mode2): the four addresses are in registers before the
 *                               first store (four gte_swc2 form each address just before its own store)
 *   gte_ldv3p(p0, p1, p2)       LWC2 of V0..V2 from three SVECTORs at three addresses in one statement (gte_ldv3 loads three in a row)
 *   gte_swc2_sxy3_at(ptr, o0, o1, o2) SWC2 of SXY0..SXY2 (data registers 12..14) to the words at ptr + o0, + o1, + o2 (constants) in one
 *                               statement: a packet's three screen points off one use of its address
 *   gte_swc2_sz3(p0, p1, p2)    SWC2 of SZ1..SZ3 (data registers 17..19) to three addresses in one statement (as gte_swc2_sz4)
 *   gte_cmd_wait(imm25)         gte_ld_wait() and the command in one statement (two nops, then the COP2 word). cc1's loop pass counts a
 *   gte_rtpt_wait(), gte_nclip_wait(), gte_avsz3_wait(), gte_rtps_wait(), gte_avsz4_wait()
 *                               loop's instructions, an asm statement as one: with separate statements it leaves constants in the loop
 *                               that the original moves out (main Mesh_draw_gouraud_tris)
 *   gte_ld_wait()               the two-instruction spacing between a LWC2 (or MTC2) and the command that reads that register
 *                               (psx-spx, "GTE Load Delay Slots"): two nops on the PS1, nothing on the PC and for m2c
 *   gte_cmd(imm25)              any COP2 command: imm25 = GTE_IMM(fake, op, sf, mx, v, cv, lm)
 *   gte_rtps() ... gte_gpl(sf)  one macro per command, with the sf/lm/mx/v/cv fields of the encoding the macro names
 *                               in include/gte_macros.inc (gte_mvmva, gte_sqr, gte_op, gte_gpf, gte_gpl take them)
 *   gte_rtv0() ... gte_lcirtr() the same file's MVMVA shorthands (rtv0, rtv0tr, rtir12, ll, lc, ...)
 *
 * Each macro is exactly the one instruction named, with two exceptions: gte_mfc2 and gte_cfc2 end in a nop. The R3000
 * reads the old value of the destination register in the instruction right after an MFC2 / CFC2 (psx-spx, "GTE Load
 * Delay Slots"), and neither cc1 2.7.2 nor the assembler fills or checks that slot for an asm statement (measured: a
 * use of the result in the next instruction is emitted as is), so the safe form carries its own nop. The _nd forms
 * are the bare instruction, for code that must place something useful in the slot itself (matching a function; the
 * caller then owns the hazard). Other GTE sequences need the caller's own spacing (a command is followed by a
 * delay before its result is read, a loaded register by two instructions before a command uses it: psx-spx,
 * "GTE Overview"); the macros add none, except that gte_ld_wait() is that spacing after a load (two nops).
 *
 * Three forms:
 *   PS1 (!VERSION_PC && !PERMUTER && !M2CTX): `__asm__ volatile` forms; cc1 2.7.2 emits the instruction word named, nothing
 *       else changes (tests/test_gte_identity.py compiles every macro through the real pipeline and checks the word).
 *   PC (VERSION_PC): calls into src/pc/gte/ (the register file and the commands). The memory forms take host pointers
 *       (docs/PLAN.md section 2.7, C2: a game pointer is a host pointer on the PC).
 *   M2CTX / PERMUTER: no asm. Each macro is a call of a declared (never defined) function, so m2c's context (pycparser)
 *       parses it and m2c shows `gte_cmd_(0x180001)` where the original has the instruction, and the permuter's cpp +
 *       cc1 accept the file. A function that uses the GTE cannot be matched by the permuter this way; that is the cost
 *       of keeping asm out of the permuter's parser. */

/* the 25-bit immediate of a COP2 command (psx-spx, "GTE Command Encoding"): bits 20-24 fake number, 19 sf, 17-18 mx,
 * 15-16 v, 13-14 cv, 10 lm, 0-5 real number; the same fields include/gte_macros.inc's `cop2op` builds */
#define GTE_IMM(fake, op, sf, mx, v, cv, lm) \
    (((fake) << 20) | ((sf) << 19) | ((mx) << 17) | ((v) << 15) | ((cv) << 13) | ((lm) << 10) | (op))

#if !defined(VERSION_PC) && !defined(PERMUTER) && !defined(M2CTX)

#define gte_mtc2(n, val) __asm__ volatile("mtc2 %0, $%1" : : "r"(val), "i"(n))
#define gte_ctc2(n, val) __asm__ volatile("ctc2 %0, $%1" : : "r"(val), "i"(n))
#define gte_mfc2(n) ({ u32 gte_v_; __asm__ volatile("mfc2 %0, $%1\n\tnop" : "=r"(gte_v_) : "i"(n)); gte_v_; })
#define gte_cfc2(n) ({ u32 gte_v_; __asm__ volatile("cfc2 %0, $%1\n\tnop" : "=r"(gte_v_) : "i"(n)); gte_v_; })
#define gte_mfc2_nd(n) ({ u32 gte_v_; __asm__ volatile("mfc2 %0, $%1" : "=r"(gte_v_) : "i"(n)); gte_v_; })
#define gte_cfc2_nd(n) ({ u32 gte_v_; __asm__ volatile("cfc2 %0, $%1" : "=r"(gte_v_) : "i"(n)); gte_v_; })
#define gte_lwc2(n, ptr, off) __asm__ volatile("lwc2 $%0, %2(%1)" : : "i"(n), "r"(ptr), "i"(off) : "memory")
#define gte_lwc2_m(n, ptr, off) __asm__ volatile("lwc2 $%0, %1" : : "i"(n), "m"(*(const u32 *)((const u8 *)(ptr) + (off))))
#define gte_swc2(n, ptr, off) __asm__ volatile("swc2 $%0, %2(%1)" : : "i"(n), "r"(ptr), "i"(off) : "memory")
#define gte_cmd(imm25) __asm__ volatile("cop2 %0" : : "i"(imm25))
#define gte_ctc2_rt(ptr) \
    __asm__ volatile("lw $12, 0(%0)\n\tlw $13, 4(%0)\n\tctc2 $12, $0\n\tctc2 $13, $1\n\tlw $12, 8(%0)\n\tlw $13, 12(%0)\n\tlw $14, 16(%0)\n\t" \
                     "ctc2 $12, $2\n\tctc2 $13, $3\n\tctc2 $14, $4" : : "r"(ptr) : "$12", "$13", "$14", "memory")
#define gte_ctc2_tr(ptr) \
    __asm__ volatile("lw $12, 20(%0)\n\tlw $13, 24(%0)\n\tctc2 $12, $5\n\tlw $14, 28(%0)\n\tctc2 $13, $6\n\tctc2 $14, $7" \
                     : : "r"(ptr) : "$12", "$13", "$14", "memory")
#define gte_ctc2_tv(ptr) \
    __asm__ volatile("lw $12, 0(%0)\n\tlw $13, 4(%0)\n\tlw $14, 8(%0)\n\tctc2 $12, $5\n\tctc2 $13, $6\n\tctc2 $14, $7" \
                     : : "r"(ptr) : "$12", "$13", "$14", "memory")
#define gte_mtc2_ircol(ptr) \
    __asm__ volatile("lhu $12, 0(%0)\n\tlhu $13, 6(%0)\n\tlhu $14, 12(%0)\n\tmtc2 $12, $9\n\tmtc2 $13, $10\n\tmtc2 $14, $11" \
                     : : "r"(ptr) : "$12", "$13", "$14", "memory")
#define gte_mfc2_ircol(ptr) \
    __asm__ volatile("mfc2 $12, $9\n\tmfc2 $13, $10\n\tmfc2 $14, $11\n\tsh $12, 0(%0)\n\tsh $13, 6(%0)\n\tsh $14, 12(%0)" \
                     : : "r"(ptr) : "$12", "$13", "$14", "memory")
#define gte_mfc2_sz3q(ptr) \
    __asm__ volatile("mfc2 $12, $19\n\tnop\n\tsra $12, $12, 2\n\tsw $12, 0(%0)" : : "r"(ptr) : "$12", "memory")
#define gte_swc2_mac(ptr) \
    __asm__ volatile("swc2 $25, 0(%0)\n\tswc2 $26, 4(%0)\n\tswc2 $27, 8(%0)" : : "r"(ptr) : "memory")
#define gte_ldv0(ptr) __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(ptr))
#define gte_ldv3(ptr) \
    __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)\n\tlwc2 $2, 8(%0)\n\tlwc2 $3, 12(%0)\n\tlwc2 $4, 16(%0)\n\tlwc2 $5, 20(%0)" : : "r"(ptr))
#define gte_swc2_sxy3(p0, p1, p2) \
    __asm__ volatile("swc2 $12, 0(%0)\n\tswc2 $13, 0(%1)\n\tswc2 $14, 0(%2)" : : "r"(p0), "r"(p1), "r"(p2) : "memory")
#define gte_swc2_sz4(p0, p1, p2, p3) \
    __asm__ volatile("swc2 $16, 0(%0)\n\tswc2 $17, 0(%1)\n\tswc2 $18, 0(%2)\n\tswc2 $19, 0(%3)" \
                     : : "r"(p0), "r"(p1), "r"(p2), "r"(p3) : "memory")
#define gte_mtc2_sxy3(x0, x1, x2) \
    __asm__ volatile("mtc2 %0, $12\n\tmtc2 %2, $14\n\tmtc2 %1, $13" : : "r"(x0), "r"(x1), "r"(x2))
#define gte_mtc2_sz3(z1, z2, z3) \
    __asm__ volatile("mtc2 %0, $17\n\tmtc2 %1, $18\n\tmtc2 %2, $19" : : "r"(z1), "r"(z2), "r"(z3))
#define gte_mtc2_sz4(z0, z1, z2, z3) \
    __asm__ volatile("mtc2 %0, $16\n\tmtc2 %1, $17\n\tmtc2 %2, $18\n\tmtc2 %3, $19" : : "r"(z0), "r"(z1), "r"(z2), "r"(z3))
#define gte_ld_wait() __asm__ volatile("nop\n\tnop")
#define gte_ldv3p(p0, p1, p2) \
    __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)\n\tlwc2 $2, 0(%1)\n\tlwc2 $3, 4(%1)\n\tlwc2 $4, 0(%2)\n\tlwc2 $5, 4(%2)" \
                     : : "r"(p0), "r"(p1), "r"(p2))
#define gte_swc2_sxy3_at(ptr, o0, o1, o2) \
    __asm__ volatile("swc2 $12, %1(%0)\n\tswc2 $13, %2(%0)\n\tswc2 $14, %3(%0)" : : "r"(ptr), "i"(o0), "i"(o1), "i"(o2) : "memory")
#define gte_swc2_sz3(p0, p1, p2) \
    __asm__ volatile("swc2 $17, 0(%0)\n\tswc2 $18, 0(%1)\n\tswc2 $19, 0(%2)" : : "r"(p0), "r"(p1), "r"(p2) : "memory")
#define gte_cmd_wait(imm25) __asm__ volatile("nop\n\tnop\n\tcop2 %0" : : "i"(imm25))

#elif defined(VERSION_PC)

u32 pc_gte_mfc2(u32 n);
void pc_gte_mtc2(u32 n, u32 value);
u32 pc_gte_cfc2(u32 n);
void pc_gte_ctc2(u32 n, u32 value);
void pc_gte_lwc2(u32 n, const void *addr);
void pc_gte_swc2(u32 n, void *addr);
void pc_gte_cmd(u32 word);
/* the multi-register moves: every value is evaluated before the first write, as on the PS1 */
static inline void pc_gte_mtc2_3(u32 na, u32 a, u32 nb, u32 b, u32 nc, u32 c) {
    pc_gte_mtc2(na, a);
    pc_gte_mtc2(nb, b);
    pc_gte_mtc2(nc, c);
}
static inline void pc_gte_mtc2_4(u32 a, u32 b, u32 c, u32 d) {
    pc_gte_mtc2(16, a);
    pc_gte_mtc2(17, b);
    pc_gte_mtc2(18, c);
    pc_gte_mtc2(19, d);
}

#define gte_mtc2(n, val) pc_gte_mtc2((n), (u32)(val))
#define gte_ctc2(n, val) pc_gte_ctc2((n), (u32)(val))
#define gte_mfc2(n) pc_gte_mfc2(n)
#define gte_cfc2(n) pc_gte_cfc2(n)
#define gte_mfc2_nd(n) pc_gte_mfc2(n)
#define gte_cfc2_nd(n) pc_gte_cfc2(n)
#define gte_lwc2(n, ptr, off) pc_gte_lwc2((n), (const void *)((const u8 *)(ptr) + (off)))
#define gte_lwc2_m(n, ptr, off) gte_lwc2(n, ptr, off)
#define gte_swc2(n, ptr, off) pc_gte_swc2((n), (void *)((u8 *)(ptr) + (off)))
#define gte_cmd(imm25) pc_gte_cmd((u32)(imm25))
#define gte_mtc2_sxy3(x0, x1, x2) pc_gte_mtc2_3(12, (u32)(x0), 14, (u32)(x2), 13, (u32)(x1))
#define gte_mtc2_sz3(z1, z2, z3) pc_gte_mtc2_3(17, (u32)(z1), 18, (u32)(z2), 19, (u32)(z3))
#define gte_mtc2_sz4(z0, z1, z2, z3) pc_gte_mtc2_4((u32)(z0), (u32)(z1), (u32)(z2), (u32)(z3))
#define gte_ld_wait() ((void)0)                 /* the model has no load delay */
#define gte_ctc2_rt(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        pc_gte_ctc2(0, gte_p_[0]); pc_gte_ctc2(1, gte_p_[1]); pc_gte_ctc2(2, gte_p_[2]); pc_gte_ctc2(3, gte_p_[3]); pc_gte_ctc2(4, gte_p_[4]); \
    } while (0)
#define gte_ctc2_tr(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        pc_gte_ctc2(5, gte_p_[5]); pc_gte_ctc2(6, gte_p_[6]); pc_gte_ctc2(7, gte_p_[7]); \
    } while (0)
#define gte_ctc2_tv(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        pc_gte_ctc2(5, gte_p_[0]); pc_gte_ctc2(6, gte_p_[1]); pc_gte_ctc2(7, gte_p_[2]); \
    } while (0)
#define gte_mtc2_ircol(ptr) \
    do { \
        const u16 *gte_p_ = (const u16 *)(ptr); \
        pc_gte_mtc2(9, gte_p_[0]); pc_gte_mtc2(10, gte_p_[3]); pc_gte_mtc2(11, gte_p_[6]); \
    } while (0)
#define gte_mfc2_ircol(ptr) \
    do { \
        u16 *gte_p_ = (u16 *)(ptr); \
        gte_p_[0] = pc_gte_mfc2(9); gte_p_[3] = pc_gte_mfc2(10); gte_p_[6] = pc_gte_mfc2(11); \
    } while (0)
#define gte_mfc2_sz3q(ptr) (*(ptr) = (s32)pc_gte_mfc2(19) >> 2)
#define gte_swc2_mac(ptr) (gte_swc2(25, ptr, 0), gte_swc2(26, ptr, 4), gte_swc2(27, ptr, 8))
#define gte_ldv0(ptr) (gte_lwc2(0, ptr, 0), gte_lwc2(1, ptr, 4))
#define gte_ldv3(ptr) \
    (gte_lwc2(0, ptr, 0), gte_lwc2(1, ptr, 4), gte_lwc2(2, ptr, 8), gte_lwc2(3, ptr, 12), gte_lwc2(4, ptr, 16), gte_lwc2(5, ptr, 20))
#define gte_swc2_sxy3(p0, p1, p2) (gte_swc2(12, p0, 0), gte_swc2(13, p1, 0), gte_swc2(14, p2, 0))
#define gte_swc2_sz4(p0, p1, p2, p3) (gte_swc2(16, p0, 0), gte_swc2(17, p1, 0), gte_swc2(18, p2, 0), gte_swc2(19, p3, 0))
#define gte_ldv3p(p0, p1, p2) \
    (gte_lwc2(0, p0, 0), gte_lwc2(1, p0, 4), gte_lwc2(2, p1, 0), gte_lwc2(3, p1, 4), gte_lwc2(4, p2, 0), gte_lwc2(5, p2, 4))
#define gte_swc2_sxy3_at(ptr, o0, o1, o2) (gte_swc2(12, ptr, o0), gte_swc2(13, ptr, o1), gte_swc2(14, ptr, o2))
#define gte_swc2_sz3(p0, p1, p2) (gte_swc2(17, p0, 0), gte_swc2(18, p1, 0), gte_swc2(19, p2, 0))
#define gte_cmd_wait(imm25) gte_cmd(imm25)

#else /* M2CTX or PERMUTER */

u32 gte_mfc2_(s32 n);
void gte_mtc2_(s32 n, u32 value);
u32 gte_cfc2_(s32 n);
void gte_ctc2_(s32 n, u32 value);
void gte_lwc2_(s32 n, const void *addr);
void gte_swc2_(s32 n, void *addr);
void gte_cmd_(u32 imm25);
void gte_mtc2_3_(s32 na, u32 a, s32 nb, u32 b, s32 nc, u32 c);
void gte_mtc2_4_(u32 a, u32 b, u32 c, u32 d);

#define gte_mtc2(n, val) gte_mtc2_((n), (u32)(val))
#define gte_ctc2(n, val) gte_ctc2_((n), (u32)(val))
#define gte_mfc2(n) gte_mfc2_(n)
#define gte_cfc2(n) gte_cfc2_(n)
#define gte_mfc2_nd(n) gte_mfc2_(n)
#define gte_cfc2_nd(n) gte_cfc2_(n)
#define gte_lwc2(n, ptr, off) gte_lwc2_((n), (const void *)((const u8 *)(ptr) + (off)))
#define gte_lwc2_m(n, ptr, off) gte_lwc2(n, ptr, off)
#define gte_swc2(n, ptr, off) gte_swc2_((n), (void *)((u8 *)(ptr) + (off)))
#define gte_cmd(imm25) gte_cmd_((u32)(imm25))
#define gte_mtc2_sxy3(x0, x1, x2) gte_mtc2_3_(12, (u32)(x0), 14, (u32)(x2), 13, (u32)(x1))
#define gte_mtc2_sz3(z1, z2, z3) gte_mtc2_3_(17, (u32)(z1), 18, (u32)(z2), 19, (u32)(z3))
#define gte_mtc2_sz4(z0, z1, z2, z3) gte_mtc2_4_((u32)(z0), (u32)(z1), (u32)(z2), (u32)(z3))
#define gte_ld_wait() ((void)0)
#define gte_ctc2_rt(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        gte_ctc2_(0, gte_p_[0]); gte_ctc2_(1, gte_p_[1]); gte_ctc2_(2, gte_p_[2]); gte_ctc2_(3, gte_p_[3]); gte_ctc2_(4, gte_p_[4]); \
    } while (0)
#define gte_ctc2_tr(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        gte_ctc2_(5, gte_p_[5]); gte_ctc2_(6, gte_p_[6]); gte_ctc2_(7, gte_p_[7]); \
    } while (0)
#define gte_ctc2_tv(ptr) \
    do { \
        const u32 *gte_p_ = (const u32 *)(ptr); \
        gte_ctc2_(5, gte_p_[0]); gte_ctc2_(6, gte_p_[1]); gte_ctc2_(7, gte_p_[2]); \
    } while (0)
#define gte_mtc2_ircol(ptr) \
    do { \
        const u16 *gte_p_ = (const u16 *)(ptr); \
        gte_mtc2_(9, gte_p_[0]); gte_mtc2_(10, gte_p_[3]); gte_mtc2_(11, gte_p_[6]); \
    } while (0)
#define gte_mfc2_ircol(ptr) \
    do { \
        u16 *gte_p_ = (u16 *)(ptr); \
        gte_p_[0] = gte_mfc2_(9); gte_p_[3] = gte_mfc2_(10); gte_p_[6] = gte_mfc2_(11); \
    } while (0)
#define gte_mfc2_sz3q(ptr) (*(ptr) = (s32)gte_mfc2_(19) >> 2)
#define gte_swc2_mac(ptr) (gte_swc2(25, ptr, 0), gte_swc2(26, ptr, 4), gte_swc2(27, ptr, 8))
#define gte_ldv0(ptr) (gte_lwc2(0, ptr, 0), gte_lwc2(1, ptr, 4))
#define gte_ldv3(ptr) \
    (gte_lwc2(0, ptr, 0), gte_lwc2(1, ptr, 4), gte_lwc2(2, ptr, 8), gte_lwc2(3, ptr, 12), gte_lwc2(4, ptr, 16), gte_lwc2(5, ptr, 20))
#define gte_swc2_sxy3(p0, p1, p2) (gte_swc2(12, p0, 0), gte_swc2(13, p1, 0), gte_swc2(14, p2, 0))
#define gte_swc2_sz4(p0, p1, p2, p3) (gte_swc2(16, p0, 0), gte_swc2(17, p1, 0), gte_swc2(18, p2, 0), gte_swc2(19, p3, 0))
#define gte_ldv3p(p0, p1, p2) \
    (gte_lwc2(0, p0, 0), gte_lwc2(1, p0, 4), gte_lwc2(2, p1, 0), gte_lwc2(3, p1, 4), gte_lwc2(4, p2, 0), gte_lwc2(5, p2, 4))
#define gte_swc2_sxy3_at(ptr, o0, o1, o2) (gte_swc2(12, ptr, o0), gte_swc2(13, ptr, o1), gte_swc2(14, ptr, o2))
#define gte_swc2_sz3(p0, p1, p2) (gte_swc2(17, p0, 0), gte_swc2(18, p1, 0), gte_swc2(19, p2, 0))
#define gte_cmd_wait(imm25) gte_cmd(imm25)

#endif

/* one macro per command: (fake number, real number, sf, mx, v, cv, lm) as include/gte_macros.inc's `cop2op` takes them */
#define gte_rtps() gte_cmd(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0))
#define gte_rtpt() gte_cmd(GTE_IMM(0x02, 0x30, 1, 0, 0, 0, 0))
#define gte_dpcl() gte_cmd(GTE_IMM(0x06, 0x29, 1, 0, 0, 0, 0))
#define gte_dcpl() gte_dpcl()                   /* psx-spx's name for the same command */
#define gte_dpcs() gte_cmd(GTE_IMM(0x07, 0x10, 1, 0, 0, 0, 0))
#define gte_dpct() gte_cmd(GTE_IMM(0x0F, 0x2A, 1, 0, 0, 0, 0))
#define gte_intpl() gte_cmd(GTE_IMM(0x09, 0x11, 1, 0, 0, 0, 0))
#define gte_ncs() gte_cmd(GTE_IMM(0x0C, 0x1E, 1, 0, 0, 0, 1))
#define gte_nct() gte_cmd(GTE_IMM(0x0D, 0x20, 1, 0, 0, 0, 1))
#define gte_ncds() gte_cmd(GTE_IMM(0x0E, 0x13, 1, 0, 0, 0, 1))
#define gte_ncdt() gte_cmd(GTE_IMM(0x0F, 0x16, 1, 0, 0, 0, 1))
#define gte_nccs() gte_cmd(GTE_IMM(0x10, 0x1B, 1, 0, 0, 0, 1))
#define gte_ncct() gte_cmd(GTE_IMM(0x11, 0x3F, 1, 0, 0, 0, 1))
#define gte_cdp() gte_cmd(GTE_IMM(0x12, 0x14, 1, 0, 0, 0, 1))
#define gte_cc() gte_cmd(GTE_IMM(0x13, 0x1C, 1, 0, 0, 0, 1))
#define gte_nclip() gte_cmd(GTE_IMM(0x14, 0x06, 0, 0, 0, 0, 0))
#define gte_avsz3() gte_cmd(GTE_IMM(0x15, 0x2D, 1, 0, 0, 0, 0))
#define gte_avsz4() gte_cmd(GTE_IMM(0x16, 0x2E, 1, 0, 0, 0, 0))
#define gte_rtpt_wait() gte_cmd_wait(GTE_IMM(0x02, 0x30, 1, 0, 0, 0, 0))
#define gte_nclip_wait() gte_cmd_wait(GTE_IMM(0x14, 0x06, 0, 0, 0, 0, 0))
#define gte_avsz3_wait() gte_cmd_wait(GTE_IMM(0x15, 0x2D, 1, 0, 0, 0, 0))
#define gte_rtps_wait() gte_cmd_wait(GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0))
#define gte_avsz4_wait() gte_cmd_wait(GTE_IMM(0x16, 0x2E, 1, 0, 0, 0, 0))
#define gte_mvmva(sf, mx, v, cv, lm) gte_cmd(GTE_IMM(0x04, 0x12, sf, mx, v, cv, lm))
#define gte_sqr(sf) gte_cmd(GTE_IMM(0x0A, 0x28, sf, 0, 0, 0, 1))
#define gte_op(sf) gte_cmd(GTE_IMM(0x17, 0x0C, sf, 0, 0, 0, 0))
#define gte_gpf(sf) gte_cmd(GTE_IMM(0x19, 0x3D, sf, 0, 0, 0, 0))
#define gte_gpl(sf) gte_cmd(GTE_IMM(0x1A, 0x3E, sf, 0, 0, 0, 0))

/* include/gte_macros.inc's convenience forms: MVMVA with a fixed (sf, mx, v, cv, lm); name = matrix, vector,
 * translation (tr = TR, bk = BK, none = no vector added) */
#define gte_rtv0() gte_mvmva(1, 0, 0, 3, 0)
#define gte_rtv1() gte_mvmva(1, 0, 1, 3, 0)
#define gte_rtv2() gte_mvmva(1, 0, 2, 3, 0)
#define gte_rtir12() gte_mvmva(1, 0, 3, 3, 0)
#define gte_rtir0() gte_mvmva(0, 0, 3, 3, 0)
#define gte_rtv0tr() gte_mvmva(1, 0, 0, 0, 0)
#define gte_rtv1tr() gte_mvmva(1, 0, 1, 0, 0)
#define gte_rtv2tr() gte_mvmva(1, 0, 2, 0, 0)
#define gte_rtirtr() gte_mvmva(1, 0, 3, 0, 0)
#define gte_rtv0bk() gte_mvmva(1, 0, 0, 1, 0)
#define gte_rtv1bk() gte_mvmva(1, 0, 1, 1, 0)
#define gte_rtv2bk() gte_mvmva(1, 0, 2, 1, 0)
#define gte_rtirbk() gte_mvmva(1, 0, 3, 1, 0)
#define gte_ll() gte_mvmva(1, 1, 0, 3, 1)
#define gte_llv0() gte_mvmva(1, 1, 0, 3, 0)
#define gte_llv1() gte_mvmva(1, 1, 1, 3, 0)
#define gte_llv2() gte_mvmva(1, 1, 2, 3, 0)
#define gte_llvir() gte_mvmva(1, 1, 3, 3, 0)
#define gte_llv0tr() gte_mvmva(1, 1, 0, 0, 0)
#define gte_llv1tr() gte_mvmva(1, 1, 1, 0, 0)
#define gte_llv2tr() gte_mvmva(1, 1, 2, 0, 0)
#define gte_llirtr() gte_mvmva(1, 1, 3, 0, 0)
#define gte_llv0bk() gte_mvmva(1, 1, 0, 1, 0)
#define gte_llv1bk() gte_mvmva(1, 1, 1, 1, 0)
#define gte_llv2bk() gte_mvmva(1, 1, 2, 1, 0)
#define gte_llirbk() gte_mvmva(1, 1, 3, 1, 0)
#define gte_lc() gte_mvmva(1, 2, 3, 1, 1)
#define gte_lcv0() gte_mvmva(1, 2, 0, 3, 0)
#define gte_lcv1() gte_mvmva(1, 2, 1, 3, 0)
#define gte_lcv2() gte_mvmva(1, 2, 2, 3, 0)
#define gte_lcvir() gte_mvmva(1, 2, 3, 3, 0)
#define gte_lcv0tr() gte_mvmva(1, 2, 0, 0, 0)
#define gte_lcv1tr() gte_mvmva(1, 2, 1, 0, 0)
#define gte_lcv2tr() gte_mvmva(1, 2, 2, 0, 0)
#define gte_lcirtr() gte_mvmva(1, 2, 3, 0, 0)
#define gte_lev0bk() gte_mvmva(1, 2, 0, 1, 0)
#define gte_lev1bk() gte_mvmva(1, 2, 1, 1, 0)
#define gte_lev2bk() gte_mvmva(1, 2, 2, 1, 0)
#define gte_leirbk() gte_mvmva(1, 2, 3, 1, 0)
#define gte_op12() gte_op(1)
#define gte_op0() gte_op(0)
#define gte_gpf12() gte_gpf(1)
#define gte_gpf0() gte_gpf(0)
#define gte_gpl12() gte_gpl(1)
#define gte_gpl0() gte_gpl(0)
#define gte_sqr12() gte_sqr(1)
#define gte_sqr0() gte_sqr(0)

#endif /* GTE_H */
