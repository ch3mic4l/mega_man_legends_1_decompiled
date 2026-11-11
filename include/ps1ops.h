#ifndef PS1OPS_H
#define PS1OPS_H

/* PS1 operations whose C meaning differs from the R3000's (docs/pc-port.md, "PS1 operations").
 *
 * PS1_SLLV(x, n): a left shift whose count comes from data (sllv/srlv use only the low 5 bits of the count). On the PS1
 * it is the plain `x << n` the game was written with, so cc1 emits the same sllv and `make check` is unchanged. On the
 * PC a count of 32 or more is undefined in C, so the count is masked as the hardware masks it. The user's ruling of
 * 2026-11-01 (docs/lane-rules.md) allows it in MATCHING code.
 *
 * PS1_SRAV(x, n): the same for a right shift whose count comes from data (srav/srlv; the signedness of x picks which).
 * The right-shift form of PS1_SLLV (st0e func_8010E8A0); the user's ruling of 2026-11-01 allows it in MATCHING code.
 *
 * PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) / PS1_SET_BYTE_PAIR(...): set two adjacent fields of one record together
 * where the original writes the pair as one store (a word over two halfwords, a halfword over two bytes). PS1 (also
 * PERMUTER and M2CTX, which parse the plain C): that one store, with the cast only here; PC: two plain stores. Limits:
 * both fields on the same base, adjacent, the pair aligned, no negative low half. The user's ruling of 2026-11-08
 * (docs/lane-rules.md) allows them in MATCHING code; stage code also names them STG_SET_HALF_PAIR / STG_SET_BYTE_PAIR
 * (include/ovl/stgrec.h). Hand-written cast stores stay refused (devicelint D14); there is no macro for a wide store
 * that names one field.
 *
 * PS1_SP_BELOW(limit): nonzero when the stack pointer is below `limit` (an unsigned compare of $sp, func_80017820). On
 * the PS1 it is one `sltu` in a volatile asm statement, which cc1 keeps before the return (a register-variable $sp lets
 * cc1 move the compare into the return's delay slot: docs/hard.md). On the PC the game runs on the host's stack, which
 * no PS1 address limits: 0, "not below".
 *
 * PS1_BREAK(hi, lo): the R3000 `break` trap, its code field as the disassembler's two parts (func_80017860: `break 1,
 * 6`). On the PS1 it is the instruction word itself (maspsx rejects the two-field `break a, b` spelling). On the PC the
 * trap stops the program through ps1_fatal, by PC_HOOK(break_trap) (src/pc/runtime/hooks.c): never silent.
 *
 * The two asm forms are allowed for func_80017820 and func_80017860 only (user ruling 2026-11-07). Under M2CTX and
 * PERMUTER (no asm in their parsers) each is a call of a declared, never defined function, as in include/gte.h. */
/*
 * PS1_DIV(n, d): a signed 32-bit division whose divisor the original does not test. cc1 follows every signed `div`
 * with its own checks: `break 7` for a zero divisor and `break 6` for INT_MIN / -1. On the PS1 (and under M2CTX and
 * PERMUTER) it is the plain `n / d`, so cc1 emits the same div and checks. On the PC both cases are undefined in C (and
 * trap on x86), so they stop through PS1_BREAK(7, 0) / PS1_BREAK(6, 0) first, with the asm's code: everything stored
 * before the division stays stored, nothing after it happens. Signed operands only (`divu` has no `break 6`). */
#ifdef VERSION_PC
#define PS1_SLLV(x, n) ((x) << ((n) & 31))
#define PS1_SRAV(x, n) ((x) >> ((n) & 31))
#else
#define PS1_SLLV(x, n) ((x) << (n))
#define PS1_SRAV(x, n) ((x) >> (n))
#endif

#ifdef VERSION_PC
#define PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#define PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#else
#define PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) (*(u32 *)&(lo_field) = (u32)(lo) | ((u32)(hi) << 16))
#define PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) (*(u16 *)&(lo_field) = (u16)((u32)(lo) | ((u32)(hi) << 8)))
#endif

#if !defined(VERSION_PC) && !defined(PERMUTER) && !defined(M2CTX)
#define PS1_SP_BELOW(limit) ({ u32 ps1_below_; __asm__ volatile("sltu\t%0,$sp,%1" : "=r"(ps1_below_) : "r"(limit)); ps1_below_; })
/* `break hi, lo` (the disassembler's spelling): opcode 0, hi in bits 16-25, lo in bits 6-15, funct 0x0D */
#define PS1_BREAK(hi, lo) __asm__ volatile(".word %0" : : "i"((((hi) & 0x3FF) << 16) | (((lo) & 0x3FF) << 6) | 0x0D))
#elif defined(VERSION_PC)
#define PS1_SP_BELOW(limit) ((void)(limit), (u32)0)
#define PS1_BREAK(hi, lo) PC_HOOK(break_trap, (hi), (lo))
#else /* M2CTX or PERMUTER */
u32 ps1_sp_below_(u32 limit);
void ps1_break_(u32 hi, u32 lo);
#define PS1_SP_BELOW(limit) ps1_sp_below_((u32)(limit))
#define PS1_BREAK(hi, lo) ps1_break_((hi), (lo))
#endif

#ifdef VERSION_PC
static inline int ps1_div_(int n, int d) {
    if (d == 0) {
        PS1_BREAK(7, 0);
    }
    if (d == -1 && n == -0x7FFFFFFF - 1) {
        PS1_BREAK(6, 0);
    }
    return n / d;
}
#define PS1_DIV(n, d) ps1_div_((n), (d))
#else
#define PS1_DIV(n, d) ((n) / (d))
#endif

#endif
