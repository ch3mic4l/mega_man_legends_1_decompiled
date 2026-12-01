# m7-mainfn1 (lane 3, r1, 2026-10-26): main FUNCTIONAL functions to a plain MATCHING form, smallest first

Range base: the master merge `524cf7a6e`. Candidates: the 228 main functions under `#ifdef NON_MATCHING` (`tools/diff.py FUNC --nonmatching` for all of them, smallest first), minus
`docs/hard/hard-m7-devsweep{1,2,3}.md`, minus functions already logged in `docs/hard*.md`, minus boot-rung functions whose C was written for the PC build.
Result of the survey: **no function matched** (only `StgFx_init_effect` MATCHes, and `devsweep` already took it); nearly every small candidate already carries a logged failure.

## func_8001782C (`src/main/game_80017618.c`, 40 B, `-G32`)

Clears in `dst` (64 words) every bit set in `src`. Target: `addiu a2,a0,0x100; li v0,-1; loop: lw t0,0(a0); lw t1,0(a1); addiu a0,a0,4; and a3,t0,t1; xor a3,a3,v0; and t1,t1,a3; sw t1,0(a1); bne a2,a0,loop; addiu a1,a1,4`.
Our output has the same instructions (the best permuter form needs operand order swaps only); the differences are register allocation only (-1 lands in `a3`, the loads in `v0`/`v1`, and the `bne` operands swap): 8 differing lines, score 75.

| form | lines / score |
|---|---|
| committed FUNCTIONAL form (`ones` local, `*dst = b & ((a & b) ^ ones)`) | 8 / 75 |
| v1: extra temp `c` with `src++` hoisted | 8 / 75 |
| v2: `ones` declared first, `(a & b) ^ ones` | 9 / 270 |
| v3: `c ^= ones; c &= b; *dst = c` | 8 / 75 |
| farm permuter, 15 min, 8 cores, job `q5xg8nef` (186,585 iterations): best `*dst = b & (ones ^ a)` + `while (end != src)` | 7 / 55 (not 0) |
| the best form with the `src++` moved before the store (w2) / a temp `c` (w1) / `ones` declared after `end` (w3) | 7 / 55, 7 / 65, 8 / 250 |

## func_800177CC (`src/main/game_80017618.c`, 20 B)

Store loop: target `sw zero,0(a0); bne a1,a0,loop; addiu a0,a0,4`. Best form so far 28 B / 4 lines (one extra instruction for the end test); no fresh form fixed it.

## `config/compilers.yaml`: `game_80031618.c` at `-G0` (a proposal for the user: decision gate D1)

The unit holds the FUNCTIONAL pool-free pair and its neighbours. Measured with a one-line `-G0` change (not committed): `Pool_defer_class20_free`, `func_8003187C`, `Pool_defer_classC0_free` and `func_80031A4C` become
MATCH with unchanged C; `func_800317AC`, `Pool_defer_class60_free` and `func_80031930` fall to 1 differing line; `make check` stays green. This is a `-G` unit amendment, so I did not make it.
Figures per function are in `docs/hard/hard-m7-swfix19.md` ("-G32 vs -G0").

## Not attempted (screened out)

`func_80031F84` reads a never-assigned local (UB, stays FUNCTIONAL by the rulings); `func_8001E4C4` and `func_80031D5C` carry a scheduling device each; every other function of 40-1200 B is in a devsweep or `docs/hard*.md` row.
