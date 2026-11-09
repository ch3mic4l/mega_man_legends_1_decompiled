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
#ifdef VERSION_PC
#define PS1_SLLV(x, n) ((x) << ((n) & 31))
#define PS1_SRAV(x, n) ((x) >> ((n) & 31))
#else
#define PS1_SLLV(x, n) ((x) << (n))
#define PS1_SRAV(x, n) ((x) >> (n))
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

#endif
