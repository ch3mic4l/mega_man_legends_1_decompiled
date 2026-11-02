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
 * Proposed in m7-stagesingle4 r3 as the right-shift form of PS1_SLLV (st0e func_8010E8A0); awaiting the user's ruling. */
#ifdef VERSION_PC
#define PS1_SLLV(x, n) ((x) << ((n) & 31))
#define PS1_SRAV(x, n) ((x) >> ((n) & 31))
#else
#define PS1_SLLV(x, n) ((x) << (n))
#define PS1_SRAV(x, n) ((x) >> (n))
#endif

#endif
