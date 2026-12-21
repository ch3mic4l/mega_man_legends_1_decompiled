# m7-fbf09a1: st06 `St06_step_intro` (F156), `PL_BASE_FROM_F09` widened (FBURN-Q1 (a))

BASE `34c255dc0b` (mml1-1.0 already merged), lane `swfix`. Ruling: user 2026-12-08 11:03, FBURN-Q1 (a): the interior-pointer macro
`PL_BASE_FROM_F09` (`include/plwork.h`) is admitted for this function; FAKEMATCH(ps1-split) if it closes, else FUNCTIONAL at the
better line count.

**Result: ruling admitted, not closed.** Every form that reaches `f00` / `f76` through `PL_BASE_FROM_F09` builds 23-25 differing
lines, worse than the logged 18-line form. The 18-line form is now the FUNCTIONAL body (`f535917352`, 47 -> 18, score 950 -> 590,
732 vs 728 B). The macro is not used in st06, so its scope (`include/plwork.h`, `tools/fakematch.py` `SCOPED_SPLIT`) is unchanged.

Every figure is from an MJS job: a trial job applies one form to the function in its own clone of the named revision, rebuilds and
runs `tools/diff.py St06_step_intro --nonmatching --unit st06/intro_cue_steps` (plain `tools/diff.py` on the unwrapped function for the
`linked` rows). No trial code is on the branch. Jobs: t1 `261208-120634-4b03b3`, t2 `261208-121129-8347d4`, t3
`261208-130052-641c6a`, t4 `261208-130558-162b2b` (all on `1abea2e37d`), t5 `261208-131030-84ad8d` (on `f535917352`).

## The landed FUNCTIONAL form (18 lines)

States 1 and 3 and the state-6 increment reach the record as `((PL_WORK *)D_800B51B0)->`; the entry local `player` serves
`func_80042238` and `f448` in state 1 (the original's `$s2`) and `f76` / `f00` in state 6. Measured 18 (590) in t1 (`p18`), again on
the commit (t5 `tip-control`; MJS `261208-131025-d34b2e`). [P13] check: no new local, no pointer, no reorder, no temp, no parked
constant, no empty block, no cast that was not there; devicelint and formlint on the range: see the report. The one thing the
logic does not explain is that the same record is spelled two ways in one function; that is why it stays FUNCTIONAL and is not
offered as plain C.

## L1: `PL_BASE_FROM_F09` (the ruled lever)

`P` = `u8 *player_mode = &((PL_WORK *)D_800B51B0)->f09;` set after `Cd_enqueue_2`, `M` =
`((PL_WORK *)PL_BASE_FROM_F09((PL_WORK *)D_800B51B0, player_mode))`. All on the 18-line form's states 0-5 (L4's guard: `player`
serves state 1 only).

| Trial (job) | State 6 | Result |
|---|---|---|
| `base` (t1) | the body at BASE | 47 (950), 708 vs 728 B |
| `p18` (t1) | `D->f09++`, `player->f76 = 0`, `player->f00 &= 0xFC` | **18 (590)**, 732 vs 728 B |
| `L1-plus`, `L1-post`, `L1-pre`, `L1-assign` (t1) | `P`; `*player_mode += 1` / `(*player_mode)++` / `++*player_mode` / `= ... + 1`; `M->f76 = 0; M->f00 &= 0xFC` | 25 (935), 740 vs 728 B, each |
| `L1-plus-sample`, `L1-post-sample`, `L1-plus-late` (t1) | the same, `f00` as an explicit read and a later write (read before or after `D_800C3570 = 2`) | 25 (935) |
| `L1-plus-f00first`, `L1-post-f00first` (t1, t3) | `M->f00 &= 0xFC` before `M->f76 = 0` | 25 (935) |
| `L1-plus-3570after` (t1, t2) | `D_800C3570 = 2` after the two record stores | 23 (640) |
| `L1-plus-quad`, `L1-post-quad` (t1) | states 2/3 through `PS1_SET/GET_BYTE_QUAD_WORD` | 25 (935) |
| `L1-plus-spawnplain` (t1) | the second spawn as `St06_intro_spawn_records + 0x28` | 25 (935) |
| `L1-plus-adv`, `L1-post-adv`, `L1-plus-adv-word` (t1) | fablepass12's advance-label shape for states 0-4 | 40 (1110) |
| `L1-plus-adv-rac` (t1) | the same with its `next_phase` read after the call | 25 (935) |
| `p18-adv` (t1) | the advance-label shape with the `p18` state 6 | 24 (715) |
| `L1pl-*` (t1, t3; 9 trials) | `PL_WORK *base = M;` (set after the increment, after the sound call, or at its use), `base->f00`, `base->f76` (or `M->f76`), both orders, `+=` and `++` | 25 (935); `...-use-3570after` 23 (640) |
| `X-ptr-f00macro`, `X-ptr-f76macro` and their `-f76first` (t4) | `P`; one field through `M`, the other `D->` | 25 (935) |

**Which insn loses `$s0` (cc1 `-da` dumps, t3 `L1-plus-f00first`, `L1pl-plus-f00first-sound`).** In `x.i.rtl` the form is what the
target needs: `(set (reg/v 135) (const (plus (symbol_ref D_800B51B0) 9)))` and the accesses as `(mem (plus (reg/v 135) -9))` /
`(mem (plus (reg/v 135) 109))`. The **first** cse pass already folds them: `x.i.cse` has `(mem (symbol_ref D_800B51B0))` for both
`f00` insns and `(mem (const (plus (symbol_ref D_800B51B0) 118)))` for `f76`; only the increment keeps `(mem (reg/v 135))`, so the
pointer lands in a scratch register (`lui v1 / addiu v1`) and the two fields get `lui at` addresses. The pointer's value is a known
constant, a `reg + offset` address and the folded constant address cost the same on this target, and cse takes the folded one. With
`base = M` the base register is known equal to the symbol and the same happens. st05's use survives because there the stepped-back
value is a call argument (`addiu a0,s0,-9`), not a memory address.

## L2 / L3 (diagnostics only; not committable, the `D_800B51B0[n]` field spelling is not ruled)

| Trial (job) | State 6 | Result |
|---|---|---|
| `L2-post`, `L2-plus`, `L2-assign` (t2) | `D_800B51B0[9]++` (`+= 1`, `= ... + 1`); `D_800B51B0[0x76] = 0; D_800B51B0[0] &= 0xFC` | 25 (935) |
| `L2-post-sample`, `L2-post-late`, `L2-assign-sample` (t2), `L2-post-f00first-sample` (t5) | `f00` as an explicit read and a later write | 25 (935) |
| `L2-post-3570after` (t2) | `D_800C3570 = 2` last | 23 (640) |
| **`L2-post-f00first`, `L2-plus-f00first`** (t2, t3; linked t5, also with the quad-word macros) | `D_800C3570 = 2; D_800B51B0[0] &= 0xFC; D_800B51B0[0x76] = 0;` | **MATCH** (unlinked and linked) |
| **`L1c-f00first`** (t3; linked t5, also with the quad-word macros) | `P`; `*player_mode += 1`; then the two constant-index stores, `f00` first | **MATCH** (unlinked and linked) |
| `L1c-plus`, `L1c-sample` (t2) | the same with `f76` first / `f00` sampled | 25 (935) |
| `L1c-f00first-3570after` (t5) | `D_800C3570 = 2` last | 8 (245) |

So the function closes when (1) `&f09` sits in a register (a pointer local or the constant-index increment both do), (2) `f00` is
written before `f76`, and (3) both are spelled as **constant addresses** of the declared array. Why (t3 dumps, `L1c-f00first`):
a constant address is forced into its own pseudo at expansion (`(set (reg 143) (symbol_ref D_800B51B0))`); cse rewrites that set
through the related value to `(plus (reg/v 135) -9)`, the `f76` address becomes `(plus (reg 143) 118)`, which keeps insn 143 alive
into the second cse pass, and there its presence makes cse keep `(plus (reg/v 135) -9)` / `(plus (reg/v 135) 109)`. With `f76`
first there is no such chain, and with any cast spelling (below) the helper set is dead after the first pass and the second pass
folds the addresses back (t5 `X-ptr-plus-cse2`: `x.i.cse` has the target's three `(plus (reg/v 135) ...)` addresses, `x.i.cse2`
the constants).

## Cast spellings with the `f00`-first order (no macro; measured to bound the result)

| Trial (t4) | State 6 | Result |
|---|---|---|
| `X-ptr-plus`, `X-ptr-post`, `X-ptr-plus-quad`, `X-ptr-sample` | `P`; increment; `D->f00 &= 0xFC; D->f76 = 0` | 25 (935) |
| `X-ptr-plus-f76first` | the same, `f76` first | 25 (935) |
| `X-noptr`, `X-noptr-local` | `D->f09++`; the two stores direct or through a late `PL_WORK *exit_player` | 21 (895), 744 vs 728 B |
| `X-ptr-local` | `P`; a late `PL_WORK *exit_player = (PL_WORK *)D_800B51B0;` for both stores | 25 (935) |
| `X-ptr-func-scope`, `X-ptr-before-call` | not measured: generator error (the declaration was not emitted; no build) | - |

The five `...-linked` rows of t4 did not build (the unwrapped non-matching body grows the overlay by 12 B, `build_arc` refuses);
they carry no figure.

## Levers left

1. **A ruled constant-address spelling of a `PL_WORK` byte field** (the note's L2 accessor, e.g.
   `#define PL_BYTE(field) D_800B51B0[STG_OFF(PL_WORK, field)]`, or retyping `D_800B51B0`). With it state 6 is
   `PL_BYTE(f09)++; ... D_800C3570 = 2; PL_BYTE(f00) &= 0xFC; PL_BYTE(f76) = 0;` and the function is byte-identical (linked, t5).
   `include/plwork.h:28-29` forbids the bare `D_800B51B0[n]` spelling today. This is a question for the user, not a change this
   task may make.
2. No permuter run (L5): its condition, an L1 form at 5 lines or fewer, was not met.
