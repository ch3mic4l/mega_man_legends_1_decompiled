# m7-hardhand5: st06 `St06_step_intro`, st1a `Stg_step_scaled_motion` (both stay FUNCTIONAL)

BASE `ef332c8dfb` (mml1-1.0 merged), lane `decomp`, Claude Opus 5.5. Source: the perm-hard1 ledger (PERMPLAN-Q1 (a)). Best permuter
scores: St06_step_intro 268, Stg_step_scaled_motion 1521. Each trial put one candidate body in the normal translation unit and scored it
with `tools/diff.py FUNC --nonmatching --unit U --by-name`. The trials ran as code-portable MJS jobs on a scratch branch that was never
merged. Jobs: `261214-231817-7e1a9e` (round 1: every row hit a harness error because the code snapshot had no `expected/`
objects, no figures) and `261214-235248-310132` (round 2, rerun with `ninja expected`). No trial code is on the branch.

## st06 `St06_step_intro` (F156): MATCH only with an unruled spelling, so it stays FUNCTIONAL

Earlier logs: `hard-m7-fbf09a1.md` (FBURN-Q1 (a) `PL_BASE_FROM_F09`; L1/L2/L3 tables), `hard-m7-astrapass6.md`, `hard-m7-fnlstage2.md`,
`hard-m7-fnlstage10.md`, `hard-m7-fnlcensus1.md`. The only difference is state 6, where the original keeps `&f09` in `$s0` and reaches
`f00` and `f76` as -9 and +0x6D from it.

| Trial | State 6 form | Result (by name) |
|---|---|---|
| S0 | committed FUNCTIONAL body (control) | 17 lines, 732/728 B (590) |
| S1 | perm-hard1 best (`new_var = (PL_WORK *)D_800B51B0` set in state 3, used for `f09++`) | not measured (round 1 harness error); ledger 268 |
| S2 | `u8 *mode = &pl->f09; (*mode)++;`, `f76` then `f00` through the cast | 26 lines, 740/728 B (950) |
| S3 | `mode` pointer as S2, `player->f76` then `player->f00` | 11 lines, 728 B (85) |
| S4 | one `PL_WORK *pl` local for all three fields | 21 lines, 744/728 B (900) |
| S5 | `D_800B51B0[9]++; ... D_800C3570 = 2; D_800B51B0[0] &= 0xFC; D_800B51B0[0x76] = 0;` (fbf09a1's L2-post-f00first, rechecked) | 6 lines, 728 B (30): only the relocation names differ (`D_800B51B8`/`D_800B51B9` against `D_800B51B0+8`/`+9`, the same addresses). fbf09a1 t5 measured this form byte-identical linked. |

The permuter's lever (a second record pointer) is the L1pl family fbf09a1 already measured (25 lines in every order). The typed spellings
with `f00` first are fbf09a1's "Cast spellings with the `f00`-first order" table (no MATCH). Only the bare `D_800B51B0[n]` spelling
(fbf09a1 lever 1, FBF09-Q1) gives the match, and `include/plwork.h` forbids it today. FBF09-Q1 has no answer in the decisions log, so
its default (c) holds: no body was committed. It needs a user ruling (the report repeats it as HARDHAND5-Q1).

## st1a `Stg_step_scaled_motion` (F227): structural, stopped early

Earlier logs: `hard-m7-astramax2.md` (F227: several hundred forms, best 19 lines at 704 B with a 0x30 frame), `hard-m7-astrapass6.md`,
`hard-m7-fnlstage5.md`, `hard-m7-fnlstage11.md` (+ variants), `hard-m7-fnlcensus1.md`.

| Trial | Form | Result (by name) |
|---|---|---|
| A0 | committed FUNCTIONAL body (control) | 49 lines (2306): frame 0x30 against 0x40 |
| A1 | A0 + one unused `VECTOR` local (diagnostic only: dead code, not committable) | 41 lines (2200): frame 0x40 now matches |
| perm-hard1 best | reuses `follow_limit` as the temporary for `vel_y * 1024` | ledger 1521 (a register-reuse device; not adopted) |

With the frame closed (A1) the rest is still structural. The original computes `s0 = record + 0x88` (the draw sub-record) inside the
position-store block and later steps it +4 to the matrix. It addresses the position directly from `s1` and not through a pointer. It
reads the high halves of fixed X and Z (`lhu 0x1E/0x26`) before the fixed-Y store, and it stores pos.y (0x16) twice: first the low half of the new
fixed Y, then the high half (`lhu 0x22`). Our body keeps the position pointer in `s0`, uses `srl` and stores pos.y once. astramax2
already measured direct position access, the typed draw record, the chained saved-coordinate stores and real 16-byte stack objects. Each
of these either leaves the frame at 0x30 or adds copies. The only form that gives the 0x40 frame without copies is a dead local, which the
rules refuse. No allowed lever is left, so the function stopped after the control and the frame diagnostic and no permuter run was made.

## Left

- St06_step_intro: the user's answer to FBF09-Q1 / HARDHAND5-Q1 (a named constant-address `PL_WORK` byte accessor). With (a) or (b),
  S5's form plus the accessor is a ready FAKEMATCH/MATCHING candidate (linked MATCH per fbf09a1 t5).
- Stg_step_scaled_motion: the 16 missing frame bytes. A real live stack object of that size (an original `SVECTOR`/`VECTOR` the code still
  reads) that does not add copies is the open lead. The double store to pos.y suggests the original typed the fixed position as
  halfword pairs.
